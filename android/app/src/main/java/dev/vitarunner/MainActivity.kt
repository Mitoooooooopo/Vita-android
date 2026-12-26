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
import android.provider.OpenableColumns


class MainActivity : ComponentActivity() {
    private lateinit var output: TextView

    private val base: File get() = getExternalFilesDir(null) ?: filesDir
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
            setOnClickListener { output.text = tail(File(base, "run_log.txt")) }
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
                val picked = File(filesDir, "picked.tmp")
                contentResolver.openInputStream(uri)!!.use { src ->
                    picked.outputStream().use { src.copyTo(it) }
                }
                val head = ByteArray(4)
                picked.inputStream().use { it.read(head) }
                val magic = String(head, Charsets.ISO_8859_1)
                val name = contentResolver.query(uri, arrayOf(OpenableColumns.DISPLAY_NAME),
                        null, null, null)?.use { if (it.moveToFirst()) it.getString(0) else null }
                    ?: "game.vpk"
                val root = File(base, "games/" + name.replace(Regex("[^A-Za-z0-9_-]"), "_"))
                val app0 = File(root, "vita_fs/app0")
                app0.deleteRecursively()
                app0.mkdirs()
                val game = when {
                    magic.startsWith("PK") -> {
                        unpack(picked, app0)
                        File(app0, "eboot.bin")
                    }
                    magic.startsWith("SCE") -> File(root, "game.self")
                        .also { picked.copyTo(it, overwrite = true) }
                    magic.endsWith("ELF") -> File(root, "game.velf")
                        .also { picked.copyTo(it, overwrite = true) }
                    else -> error("not a VPK, SELF or VELF")
                }
                picked.delete()
                runOnUiThread {
                    output.text = ""
                    startActivity(Intent(this, GameActivity::class.java)
                        .putExtra("vpk", game.absolutePath)
                        .putExtra("root", root.absolutePath))
                }
            } catch (e: Exception) {
                File(filesDir, "picked.tmp").delete()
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
