# Forge 3D - ProGuard rules for Godot Android editor
# Godot uses JNI, reflection, and dynamic class loading heavily.

# Keep Godot editor classes
-keep class org.godotengine.editor.** { *; }
-keep class org.godotengine.godot.** { *; }

# Keep JNI methods
-keepclasseswithmembernames class * {
    native <methods>;
}

# Keep reflection usage
-keepclassmembers class * {
    public <fields>;
    public <methods>;
}

# Keep Android components
-keep class * extends android.app.Activity
-keep class * extends android.app.Application
-keep class * extends android.app.Service
-keep class * extends android.content.BroadcastReceiver
-keep class * extends android.content.ContentProvider

# Keep enums
-keepclassmembers enum * {
    public static **[] values();
    public static ** valueOf(java.lang.String);
}

# Keep annotations
-keep @interface *
-keep class * extends java.lang.annotation.Annotation { *; }

# Don't warn about missing classes
-dontwarn org.godotengine.**
-dontwarn org.khronos.**
