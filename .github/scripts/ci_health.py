# 从工作流记录判断近期运行情况。使用带时区的 UTC 时间比较窗口，避免执行机器的本地时区影响告警。
from datetime import datetime, timedelta, timezone
import json
import os
from pathlib import Path
import subprocess


REPOSITORY = os.environ["GITHUB_REPOSITORY"]
NOW = datetime.now(timezone.utc)
TITLE = "CI 健康告警"


def gh(*args: str) -> str:
    return subprocess.check_output(["gh", *args], text=True).strip()


def api(path: str):
    return json.loads(gh("api", f"repos/{REPOSITORY}/{path}"))


def datetime_utc(timestamp: str) -> datetime:
    return datetime.fromisoformat(timestamp.replace("Z", "+00:00"))


def collect() -> list[str]:
    findings = []
    branch = api("branches/main")
    main_sha = branch["commit"]["sha"]
    main_runs = api(f"actions/workflows/ci.yml/runs?branch=main&event=push&head_sha={main_sha}")
    latest_main_run = next(iter(main_runs["workflow_runs"]), None)
    if latest_main_run:
        if latest_main_run["status"] == "completed" and latest_main_run["conclusion"] != "success":
            findings.append(f"主分支 `{main_sha[:12]}` 的 CI 结果为 "
                            f"`{latest_main_run['conclusion']}`，见[运行]({latest_main_run['html_url']})。")
        elif latest_main_run["status"] in {"queued", "pending", "waiting", "requested"}:
            if NOW - datetime_utc(latest_main_run["created_at"]) > timedelta(minutes=15):
                findings.append(f"主分支 [CI]({latest_main_run['html_url']}) 已排队超过 15 分钟。")
    else:
        commit_time = datetime_utc(branch["commit"]["commit"]["committer"]["date"])
        if NOW - commit_time > timedelta(minutes=5):
            findings.append(f"主分支 `{main_sha[:12]}` 缺少 push CI 运行。")

    workflow = api("actions/workflows/ci.yml")
    scheduled = api("actions/workflows/ci.yml/runs?branch=main&event=schedule&status=success&per_page=1")
    last_success = next(iter(scheduled["workflow_runs"]), None)
    last_time = last_success["updated_at"] if last_success else workflow["created_at"]
    if NOW - datetime_utc(last_time) > timedelta(days=8):
        findings.append("每周干净构建已超过 8 天没有成功记录。")

    pull_requests = json.loads(gh(
        "pr", "list", "-R", REPOSITORY, "--base", "main", "--limit", "100",
        "--json", "number,url,isDraft,updatedAt,mergeable,statusCheckRollup",
    ))
    for pr in pull_requests:
        if pr["isDraft"] or pr["mergeable"] == "CONFLICTING":
            continue
        age = NOW - datetime_utc(pr["updatedAt"])
        checks = [check for check in pr["statusCheckRollup"] if check.get("workflowName") == "CI"]
        if not checks and age > timedelta(minutes=5):
            findings.append(f"[PR #{pr['number']}]({pr['url']}) 尚未报告 CI 检查。")
        elif checks and age > timedelta(minutes=15) and all(
            check.get("status") in {"QUEUED", "PENDING", "WAITING", "REQUESTED"} for check in checks
        ):
            findings.append(f"[PR #{pr['number']}]({pr['url']}) 的 CI 已排队超过 15 分钟。")
    return findings


findings = collect()
body = "\n".join(f"- {finding}" for finding in findings)
with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as summary:
    print(body or "主分支与 PR 检查无监测异常。", file=summary)
issues = json.loads(gh("issue", "list", "-R", REPOSITORY, "--limit", "100", "--json", "number,title,body"))
existing = next((issue for issue in issues if issue["title"] == TITLE), None)
if body:
    body += "\n\n修复后由下一次巡检确认恢复。[查看 Actions](https://github.com/" + REPOSITORY + "/actions)。"
    report = Path(os.environ["RUNNER_TEMP"]) / "ci-health.md"
    report.write_text(body, encoding="utf-8")
    if existing is None:
        gh("issue", "create", "-R", REPOSITORY, "--title", TITLE, "--body-file", str(report),
           "--assignee", REPOSITORY.split("/")[0])
    elif existing["body"].strip() != body.strip():
        gh("issue", "edit", str(existing["number"]), "-R", REPOSITORY, "--body-file", str(report))
elif existing:
    gh("issue", "close", str(existing["number"]), "-R", REPOSITORY)
