package org.simplecommkit.ble.probe

import android.Manifest
import android.app.Activity
import android.content.pm.PackageManager
import android.graphics.Typeface
import android.os.Build
import android.os.Bundle
import android.util.Log
import android.view.ViewGroup
import android.widget.ArrayAdapter
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ListView
import android.widget.ScrollView
import android.widget.TextView
import java.util.concurrent.atomic.AtomicBoolean
import org.simplecommkit.ble.NativeBle

/** Foreground C++ integration harness with manual device selection. */
class MainActivity : Activity() {
    companion object {
        private const val PERMISSIONS_REQUEST = 1
        @JvmStatic private external fun nativeUninitialized(): String
        @JvmStatic private external fun nativeScan(): String
        @JvmStatic private external fun nativeIm948(address: String): String
        @JvmStatic private external fun nativePhy(address: String, waitSeconds: Int): String
        @JvmStatic private external fun nativePhySwitch(address: String, waitSeconds: Int): String
        @JvmStatic private external fun nativeScanDevices(seconds: Int): String
    }

    private data class Device(val address: String, val name: String, val rssi: Int) {
        val title: String get() = if (name.isBlank()) "未命名设备" else name
        val label: String get() = title + "\n" + address + "   RSSI " + rssi
    }

    private lateinit var statusView: TextView
    private lateinit var selectedView: TextView
    private lateinit var resultView: TextView
    private lateinit var resultScroll: ScrollView
    private lateinit var deviceList: ListView
    private lateinit var scanButton: Button
    private lateinit var regressionButton: Button
    private lateinit var phyButton: Button
    private lateinit var switchButton: Button
    private lateinit var im948Button: Button
    private lateinit var adapter: ArrayAdapter<String>
    private val devices = mutableListOf<Device>()
    private var selected: Device? = null
    private var loaded = false
    private var backendReady = false
    private val busy = AtomicBoolean(false)

    override fun onCreate(state: Bundle?) {
        super.onCreate(state)
        buildUi()
        val missing = missingPermissions()
        if (missing.isEmpty()) start() else requestPermissions(missing, PERMISSIONS_REQUEST)
    }

    override fun onRequestPermissionsResult(code: Int, permissions: Array<String>, results: IntArray) {
        super.onRequestPermissionsResult(code, permissions, results)
        if (code != PERMISSIONS_REQUEST) return
        if (results.any { it != PackageManager.PERMISSION_GRANTED }) {
            status("缺少蓝牙权限，请重新打开应用并授权")
            return
        }
        start()
    }

    private fun dp(value: Int): Int = (value * resources.displayMetrics.density).toInt()

    private fun buildUi() {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(12), dp(12), dp(12), dp(12))
        }
        val firstRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        val secondRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        scanButton = Button(this).apply { text = "扫描设备" }
        regressionButton = Button(this).apply { text = "扫描回归" }
        phyButton = Button(this).apply { text = "测试 PHY" }
        switchButton = Button(this).apply { text = "PHY 切换" }
        im948Button = Button(this).apply { text = "测试 IM948" }
        for (button in listOf(scanButton, regressionButton, phyButton, switchButton, im948Button))
            (if (button === scanButton || button === regressionButton) firstRow else secondRow).addView(
                button, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
        statusView = TextView(this).apply { textSize = 13f; setPadding(0, dp(6), 0, dp(6)) }
        selectedView = TextView(this).apply { text = "未选择设备"; textSize = 13f; setPadding(0, dp(2), 0, dp(2)) }
        adapter = ArrayAdapter(this, android.R.layout.simple_list_item_1, mutableListOf<String>())
        deviceList = ListView(this).apply {
            this.adapter = this@MainActivity.adapter
            choiceMode = ListView.CHOICE_MODE_SINGLE
            setOnItemClickListener { _, _, position, _ ->
                val device = devices.getOrNull(position) ?: return@setOnItemClickListener
                selected = device
                this@MainActivity.selectedView.text = "已选择：" + device.title + "  " + device.address
                updateButtons()
            }
        }
        resultView = TextView(this).apply {
            textSize = 11f
            typeface = Typeface.MONOSPACE
            setTextIsSelectable(true)
        }
        resultScroll = ScrollView(this).apply { addView(resultView) }
        root.addView(firstRow)
        root.addView(secondRow)
        root.addView(statusView)
        root.addView(selectedView)
        root.addView(deviceList, LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1.2f))
        root.addView(resultScroll, LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f))
        setContentView(root)
        scanButton.setOnClickListener { scanDevices() }
        regressionButton.setOnClickListener { runScanRegression() }
        phyButton.setOnClickListener { runTest("PHY") { address -> nativePhy(address, 5) } }
        switchButton.setOnClickListener { runTest("PHY 切换") { address -> nativePhySwitch(address, 5) } }
        im948Button.setOnClickListener { runTest("IM948") { address -> nativeIm948(address) } }
        updateButtons()
    }

    private fun missingPermissions(): Array<String> {
        val needed = if (Build.VERSION.SDK_INT >= 31)
            listOf(Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT)
        else listOf(Manifest.permission.ACCESS_FINE_LOCATION)
        return needed.filter { checkSelfPermission(it) != PackageManager.PERMISSION_GRANTED }.toTypedArray()
    }

    private fun start() {
        val address = intent.getStringExtra("device_address")
        val scanOnly = intent.getBooleanExtra("run_scan", false)
        if (address != null || scanOnly) {
            autoRun(address, scanOnly)
            return
        }
        status("正在初始化…")
        setBusy(true)
        Thread {
            val failure = try { prepare(); null } catch (failure: Throwable) { failure.toString() }
            runOnUiThread {
                setBusy(false)
                status(if (failure == null) "就绪：扫描后点击设备，再选择测试" else "初始化失败：$failure")
            }
        }.start()
    }

    private fun autoRun(address: String?, scanOnly: Boolean) {
        val phyOnly = intent.getBooleanExtra("phy_only", false)
        val phySwitch = intent.getBooleanExtra("phy_switch", false)
        val phyWait = intent.getIntExtra("phy_wait_seconds", 5)
        status("自动测试运行中…")
        setBusy(true)
        Thread {
            val result = try {
                loadLibraries()
                val initialization = nativeUninitialized()
                NativeBle.initialize(applicationContext)
                backendReady = true
                val test = when {
                    scanOnly -> nativeScan()
                    phySwitch -> nativePhySwitch(requireNotNull(address), phyWait)
                    phyOnly -> nativePhy(requireNotNull(address), phyWait)
                    else -> nativeIm948(requireNotNull(address))
                }
                initialization + "\n" + test
            } catch (failure: Throwable) { "FAIL: $failure" }
            writeResult(result, append = false)
            runOnUiThread {
                appendResult(result + "\n")
                status("自动测试完成")
                setBusy(false)
            }
        }.start()
    }

    private fun loadLibraries() {
        if (loaded) return
        System.loadLibrary("SimpleCommKitUtil")
        System.loadLibrary("SimpleCommKitBle")
        System.loadLibrary("BleProbe")
        loaded = true
    }

    private fun prepare() {
        loadLibraries()
        if (!backendReady) {
            NativeBle.initialize(applicationContext)
            backendReady = true
        }
    }

    private fun scanDevices() {
        if (!claimBusy()) return
        status("扫描中…")
        Thread {
            val raw = try { prepare(); nativeScanDevices(4) } catch (failure: Throwable) { "!ERROR\t$failure" }
            runOnUiThread {
                val error = applyDevices(raw)
                setBusy(false)
                status(if (error == null) "发现 ${devices.size} 个设备，点击列表选择" else "扫描失败：$error")
            }
        }.start()
    }

    private fun runScanRegression() {
        if (!claimBusy()) return
        status("扫描回归运行中…")
        appendResult("\n===== 扫描回归 =====\n")
        Thread {
            val output = try { prepare(); nativeScan() } catch (failure: Throwable) { "FAIL: $failure" }
            writeResult(output, append = true)
            runOnUiThread {
                appendResult(output + "\n")
                status("扫描回归完成")
                setBusy(false)
            }
        }.start()
    }

    private fun runTest(label: String, test: (String) -> String) {
        val device = selected
        if (device == null) {
            status("请先扫描并选择设备")
            return
        }
        if (!claimBusy()) return
        status("$label 运行中…")
        appendResult("\n===== $label ${device.address} =====\n")
        Thread {
            val output = try { prepare(); test(device.address) } catch (failure: Throwable) { "FAIL: $failure" }
            writeResult(output, append = true)
            runOnUiThread {
                appendResult(output + "\n")
                status("$label 完成")
                setBusy(false)
            }
        }.start()
    }

    private fun applyDevices(raw: String): String? {
        val previous = selected?.address
        devices.clear()
        var error: String? = null
        raw.lineSequence().filter { it.isNotBlank() }.forEach { line ->
            if (line.startsWith("!ERROR\t")) {
                error = line.substringAfter("!ERROR\t")
            } else {
                val parts = line.split('\t', limit = 3)
                if (parts.size == 3)
                    devices.add(Device(parts[0], parts[1], parts[2].toIntOrNull() ?: 0))
            }
        }
        devices.sortByDescending { it.rssi }
        adapter.clear()
        adapter.addAll(devices.map { it.label })
        adapter.notifyDataSetChanged()
        selected = devices.firstOrNull { it.address == previous }
        selectedView.text = selected?.let { "已选择：" + it.title + "  " + it.address } ?: "未选择设备"
        selected?.let { device ->
            val index = devices.indexOf(device)
            if (index >= 0) deviceList.setItemChecked(index, true)
        }
        updateButtons()
        return error
    }

    private fun claimBusy(): Boolean {
        if (!backendReady || !busy.compareAndSet(false, true)) return false
        updateButtons()
        return true
    }

    private fun setBusy(value: Boolean) {
        busy.set(value)
        updateButtons()
    }

    private fun updateButtons() {
        val idle = backendReady && !busy.get()
        scanButton.isEnabled = idle
        regressionButton.isEnabled = idle
        phyButton.isEnabled = idle && selected != null
        switchButton.isEnabled = idle && selected != null
        im948Button.isEnabled = idle && selected != null
    }

    private fun status(text: String) {
        statusView.text = text
        Log.i("SCKBleProbe", text)
    }

    private fun appendResult(text: String) {
        resultView.append(text)
        resultScroll.post { resultScroll.fullScroll(ScrollView.FOCUS_DOWN) }
    }

    private fun writeResult(text: String, append: Boolean) {
        try {
            val mode = if (append) MODE_PRIVATE or MODE_APPEND else MODE_PRIVATE
            openFileOutput("result.txt", mode).use { it.write(text.toByteArray()) }
        } catch (failure: Throwable) {
            Log.w("SCKBleProbe", "write result failed: $failure")
        }
    }
}
