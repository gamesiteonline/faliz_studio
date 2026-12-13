package com.gamesiteonline.faliz_studio;

import android.os.Bundle;
import androidx.annotation.NonNull;
import io.flutter.embedding.android.FlutterActivity;
import io.flutter.embedding.engine.FlutterEngine;
import io.flutter.plugin.common.MethodChannel;
import java.io.File;

/** FALIZ STUDIO host activity: exposes app storage paths to Dart. */
public class MainActivity extends FlutterActivity {
    private static final String CHANNEL = "faliz/paths";

    @Override
    public void configureFlutterEngine(@NonNull FlutterEngine engine) {
        super.configureFlutterEngine(engine);
        new MethodChannel(engine.getDartExecutor().getBinaryMessenger(), CHANNEL)
            .setMethodCallHandler((call, result) -> {
                switch (call.method) {
                    case "filesDir":
                        result.success(getFilesDir().getAbsolutePath());
                        break;
                    case "cacheDir":
                        result.success(getCacheDir().getAbsolutePath());
                        break;
                    case "externalFilesDir": {
                        File f = getExternalFilesDir(null);
                        result.success(f != null ? f.getAbsolutePath() : getFilesDir().getAbsolutePath());
                        break;
                    }
                    case "appVersion":
                        result.success("0.1.0");
                        break;
                    default:
                        result.notImplemented();
                }
            });
    }
}
