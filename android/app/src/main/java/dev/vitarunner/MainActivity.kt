package dev.vitarunner

import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import androidx.activity.ComponentActivity
import androidx.activity.result.contract.ActivityResultContracts
import java.io.File
import java.io.RandomAccessFile
import java.util.zip.ZipInputStream
import kotlin.concurrent.thread

class MainActivity : ComponentActivity() {
    private lateinit var output: TextView

    private val pick = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) install(uri)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        output = TextView(this).apply { setTextIsSelectable(true); textSize = 11f }
        val open = Button(this).apply {
            text = "Open VPK"
            setOnClickListener { pick.launch(arrayOf("*/*")) }
        }
        val log = Button(this).apply {
            text = "View log"
            setOnClickListener { output.text = tail(File(filesDir, "run_log.txt")) }
        }
        setContentView(LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(32, 64, 32, 32)
            addView(open)
            addView(log)
            addView(ScrollView(context).apply { addView(output) })
        })
    }

    private fun install(uri: Uri) {
        output.text = "Installing..."
        thread {
            try {
                val vpk = File(filesDir, "game.vpk")
                contentResolver.openInputStream(uri)!!.use { src ->
                    vpk.outputStream().use { src.copyTo(it) }
                }
                unpack(vpk, File(filesDir, "vita_fs/app0"))
                runOnUiThread {
                    output.text = ""
                    startActivity(Intent(this, GameActivity::class.java)
                        .putExtra("vpk", vpk.absolutePath))
                }
            } catch (e: Exception) {
                runOnUiThread { output.text = "Install failed: $e" }
            }
        }
    }

    private fun unpack(vpk: File, dest: File) {
        dest.deleteRecursively()
        dest.mkdirs()
        val root = dest.canonicalPath + File.separator
        ZipInputStream(vpk.inputStream().buffered()).use { zip ->
            while (true) {
                val entry = zip.nextEntry ?: break
                val out = File(dest, entry.name)
                require(out.canonicalPath.startsWith(root)) { "bad path in VPK" }
                if (entry.isDirectory) {
                    out.mkdirs()
                } else {
                    out.parentFile?.mkdirs()
                    out.outputStream().use { zip.copyTo(it) }
                }
            }
        }
    }

    private fun tail(file: File, max: Int = 32_000): String {
        if (!file.exists()) return "No log yet"
        RandomAccessFile(file, "r").use { f ->
            val n = minOf(f.length(), max.toLong()).toInt()
            f.seek(f.length() - n)
            val bytes = ByteArray(n)
            f.readFully(bytes)
            return String(bytes)
        }
    }
}
