# 在这里添加项目专用的 ProGuard 规则。
# 默认情况下，此文件中的规则追加到
# in E:\developSoftware\Android\SDK/tools/proguard/proguard-android.txt
# 可以在 build.gradle 中调整 proguardFiles 配置项，
# 修改引入规则文件的路径和顺序。
#
# 详情参阅下方文档。
#   http://developer.android.com/guide/developing/tools/proguard.html

# 可以在这里添加项目专用的保留规则。

# 如果在 WebView 中使用 JavaScript，取消下方规则的注释，
# 并为暴露给 JavaScript 的接口填写完整的 Java 类名。
#
#-keepclassmembers class fqcn.of.javascript.interface.for.webview {
#   public *;
#}

# 发布版中 Cocos2d-x 的保留规则。
-keep public class org.cocos2dx.** { *; }
-dontwarn org.cocos2dx.**
-keep public class com.chukong.** { *; }
-dontwarn com.chukong.**
-keep public class com.huawei.android.** { *; }
-dontwarn com.huawei.android.**

# 发布版中 Apache HTTP 的保留规则。
-keep class org.apache.http.** { *; }
-dontwarn org.apache.http.**

# 发布版中 Android WebView 的保留规则。使用 WebView 时可取消注释。
#-keep public class android.net.http.SslError
#-keep public class android.webkit.WebViewClient

#-dontwarn android.webkit.WebView
#-dontwarn android.net.http.SslError
#-dontwarn android.webkit.WebViewClient