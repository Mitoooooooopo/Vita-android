package dev.vitarunner

import java.io.File
import org.libsdl.app.SDLActivity

class GameActivity : SDLActivity() {
    override fun getLibraries() = arrayOf("SDL2", "vitacore")

    override fun getArguments() = arrayOf(
        intent.getStringExtra("vpk") ?: "",
        filesDir.absolutePath,
        File(filesDir, "run_log.txt").absolutePath
    )
}
