package org.weirdmagic.fct;

import android.app.Activity;
import android.os.Bundle;
import android.widget.TextView;
import android.view.Gravity;
import java.io.*;

public class MainActivity extends Activity {
    static { System.loadLibrary("fct"); }
    private native String probeCore(String assetDirectory);

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        TextView status = new TextView(this);
        status.setGravity(Gravity.CENTER);
        status.setTextSize(22);
        setContentView(status);
        try {
            for (String name : new String[]{"WM-FCT.EXE.FLAT", "solflr_2_embedded.s3m", "endtune_embedded.s3m"}) {
                try (InputStream input = getAssets().open(name);
                     OutputStream output = new FileOutputStream(new File(getFilesDir(), name))) {
                    byte[] buffer = new byte[65536];
                    int count;
                    while ((count = input.read(buffer)) != -1) output.write(buffer, 0, count);
                }
            }
            status.setText(probeCore(getFilesDir().getAbsolutePath()));
        } catch (Exception error) {
            status.setText("Asset initialization failed: " + error);
        }
    }
}
