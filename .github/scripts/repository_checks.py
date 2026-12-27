# 静态检查要区分字符串字面量和注释。若直接按双斜杠切行，带网址的字符串会被截断，后续路径检查也会失真。
import os
from pathlib import Path
import re
import subprocess
from urllib.parse import unquote, urlsplit
from zipfile import ZipFile


# Match literals alongside comments so a URL or quoted delimiter stays intact.
CPP_LITERAL_OR_COMMENT = re.compile(
    r'''(?P<literal>R"(?P<delimiter>[^\s()\\]{0,16})\(.*?\)(?P=delimiter)"'''
    r'''|"(?:\\.|[^"\\\n])*"|(?<!\w)(?:u8|[LuU])?'(?:\\.|[^'\\\n])+')'''
    r'''|//[^\n]*|/\*.*?\*/''',
    re.DOTALL,
)


def git_paths(*args: str) -> set[str]:
    output = subprocess.check_output(["git", *args])
    return {path.decode() for path in output.split(b"\0") if path}


tracked = git_paths("ls-files", "-z")
event = os.environ["EVENT"]
# The first parent is the base used to build the checked-out PR merge commit.
changed = (
    git_paths("diff", "--name-only", "--no-renames", "-z", "HEAD^1", "HEAD")
    if event == "pull_request" else tracked
)
errors = []
cmake = Path("CMakeLists.txt").read_text(encoding="utf-8")
registered = set(re.findall(r"(?m)^\s*(Classes/[^\s)]+\.(?:h|cpp))\s*$", cmake))
project_sources = {
    path for path in tracked
    if path.startswith("Classes/") and path.endswith((".h", ".cpp"))
}
# Empty tracked placeholders do not participate in the build.
unregistered = {path for path in project_sources - registered if Path(path).stat().st_size}
for path in sorted((registered - project_sources) | unregistered):
    errors.append(f"CMake source registration mismatch: {path}")

for path in sorted(project_sources):
    source = Path(path).read_text(encoding="utf-8-sig")
    code = CPP_LITERAL_OR_COMMENT.sub(lambda match: match["literal"] or " ", source)
    for resource in re.findall(r'"(audio/[^"\n]+\.mp3|(?:backgrounds|cards|cg|characters|effects|fonts|hud|opening)/[^"\n]+\.[a-zA-Z0-9]+)"', code):
        if f"Resources/{resource}" not in tracked:
            errors.append(f"{path}: missing resource or case mismatch: {resource}")

for path in sorted(changed & tracked):
    if not path.endswith(".md") or path.startswith("cocos2d/"):
        continue
    text = Path(path).read_text(encoding="utf-8-sig")
    text = re.sub(r"(?ms)^\s*```.*?^\s*```[^\n]*", "", text)
    for target in re.findall(r"(?<!!)\[[^\]\n]+\]\(([^\s()]+)\)", text):
        url = urlsplit(target)
        if not url.scheme and not url.netloc and url.path:
            destination = Path(path).parent / unquote(url.path)
            if not destination.exists():
                errors.append(f"{path}: missing local Markdown link: {target}")

for index in range(18):
    path = f"Resources/opening/reel-{index}.zip"
    with ZipFile(path) as reel:
        if reel.namelist() != [f"{frame}.webp" for frame in range(72)] or reel.testzip():
            errors.append(f"{path}: missing or corrupt film frames")

if errors:
    raise SystemExit("\n".join(errors))

workflow = any(path.startswith(".github/") for path in changed)
shared = workflow or any(
    path == "CMakeLists.txt" or path.startswith(("Classes/", "Resources/", "cocos2d/"))
    for path in changed
)
all_builds = event in {"schedule", "workflow_dispatch", "merge_group"}
windows = shared or all_builds or event == "push" or any(path.startswith("proj.win32/") for path in changed)
core = all_builds or event == "push" or workflow or any(
    path == "CMakeLists.txt" or path.startswith(("Classes/core/", "Classes/network/", "tests/")) for path in changed
)
apple_shared = any(path.startswith("proj.ios_mac/") and not path.startswith(
    ("proj.ios_mac/mac/", "proj.ios_mac/ios/")) for path in changed)
macos = all_builds or (event == "pull_request" and (
    shared or apple_shared or any(path.startswith("proj.ios_mac/mac/") for path in changed)
))
ios = all_builds or shared or apple_shared or any(path.startswith("proj.ios_mac/ios/") for path in changed)
android = all_builds or shared or any(path.startswith("proj.android/") for path in changed)
with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as output:
    for name, needed in {"workflow": workflow, "windows": windows, "core": core, "macos": macos,
                         "ios": ios, "android": android}.items():
        print(f"{name}={str(needed).lower()}", file=output)
