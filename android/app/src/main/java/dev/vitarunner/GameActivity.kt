package dev.vitarunner

import java.io.File
import org.libsdl.app.SDLActivity
import android.os.Bundle 
import android.view.ViewGroup

class GameActivity : SDLActivity() {
    override fun getLibraries() = arrayOf("SDL2", "vitacore")

    override fun getArguments(): Array<String> {
        val base = getExternalFilesDir(null) ?: filesDir
        return arrayOf(
            intent.getStringExtra("vpk") ?: "",
            intent.getStringExtra("root") ?: base.absolutePath,
            File(base, "run_log.txt").absolutePath)
    }
    
    override fun onCreate(state: Bundle?) {
        super.onCreate(state)
        addContentView(VirtualPad(this), ViewGroup.LayoutParams(-1, -1))
    }
}

