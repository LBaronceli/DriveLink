package local.drivelink

import android.Manifest.permission.*
import android.annotation.SuppressLint
import android.bluetooth.*
import android.bluetooth.le.*
import android.content.*
import android.graphics.*
import android.os.*
import android.provider.Settings
import android.view.*
import android.widget.*
import androidx.activity.ComponentActivity

val serviceId=java.util.UUID.fromString("6f0a0001-7e4b-4c3d-a909-24f275bb1100")
fun Context.permissions()=if(Build.VERSION.SDK_INT>=31) arrayOf(BLUETOOTH_SCAN,BLUETOOTH_CONNECT) else arrayOf(ACCESS_FINE_LOCATION)
fun Context.ready()=permissions().all{checkSelfPermission(it)==android.content.pm.PackageManager.PERMISSION_GRANTED}
fun Context.phoneName()=phoneLabel(prefs.getString("phoneName",null).orEmpty()).ifBlank{
    phoneLabel(Build.MODEL).ifBlank{"Android"}
}
val Context.prefs get()=getSharedPreferences("drive",0)
@SuppressLint("MissingPermission","SetTextI18n")
class MainActivity: ComponentActivity(){
    val main=Handler(Looper.getMainLooper())
    val media by lazy{Media(this){showState()}}
    val adapter by lazy{getSystemService(BluetoothManager::class.java).adapter}
    lateinit var root:LinearLayout
    lateinit var status:TextView
    lateinit var preview:ImageView
    lateinit var artLine:TextView
    lateinit var song:TextView
    lateinit var devices:LinearLayout
    val controls=mutableMapOf<String,Button>()
    val seen=mutableSetOf<String>()
    var scanning=false
    fun dp(n:Int)=(resources.displayMetrics.density*n).toInt()
    fun label(s:String,size:Int=16,color:String="#DAE6EE")=TextView(this).apply{
        text=s;textSize=size.toFloat();setTextColor(Color.parseColor(color));setPadding(0,dp(7),0,dp(7));root.addView(this)
    }
    fun button(s:String,parent:LinearLayout=root,action:()->Unit)=Button(this).apply{
        text=s;isAllCaps=false
        backgroundTintList=android.content.res.ColorStateList.valueOf(Color.parseColor("#21394A"))
        setOnClickListener{action()};parent.addView(this)
    }
    fun row()=LinearLayout(this).also{root.addView(it)}
    override fun onCreate(b:Bundle?){
        super.onCreate(b)
        root=LinearLayout(this).apply{orientation=LinearLayout.VERTICAL;setBackgroundColor(0xff0c1822.toInt())}
        setContentView(ScrollView(this).apply{addView(root)})
        root.setOnApplyWindowInsetsListener{v,i->
            v.setPadding(dp(20),i.systemWindowInsetTop+dp(16),dp(20),i.systemWindowInsetBottom+dp(16));i
        }
        label("DriveLink  0.5.5",32,"#66ECD1")
        status=label("")
        label("Now playing",21,"#66ECD1")
        val coverRow=row()
        preview=ImageView(this).apply{
            contentDescription="Cover sent to screen"
            coverRow.addView(this,LinearLayout.LayoutParams(dp(76),dp(76)))
        }
        artLine=TextView(this).apply{
            textSize=16f;setPadding(dp(10),dp(8),0,0);setTextColor(0xff66ecd1.toInt())
            coverRow.addView(this,LinearLayout.LayoutParams(0,-2,1f))
        }
        button("Reload cover"){
            Hub.reload++;Hub.access?.rescan();Hub.changed?.invoke()
        }
        song=label("")
        val r=row()
        for((op,name) in listOf("PREVIOUS" to "Prev","PLAY" to "Play","PAUSE" to "Pause","NEXT" to "Next")){
            controls[op]=button(name,r){
                runCatching{media.dispatch(media.state().put("operation",op));Hub.changed?.invoke();showState()}.onFailure{Hub.note("Player unavailable")}
            }.apply{layoutParams=LinearLayout.LayoutParams(0,dp(54),1f)}
        }
        button("Choose player"){
            val list=media.players.values.distinctBy{it.packageName}
            android.app.AlertDialog.Builder(this).setItems((listOf("Automatic")+list.map{source(it.packageName)}).toTypedArray()){_,i->
                val pkg=list.getOrNull(i-1)?.packageName
                prefs.edit().putString("player",pkg).apply()
                media.refresh();Hub.changed?.invoke()
            }.show()
        }
        label("Connect a screen",21,"#66ECD1")
        val nameButton=button("Phone name · "+phoneName()){}
        nameButton.setOnClickListener{
            val field=EditText(this).apply{
                setText(phoneName());selectAll();isSingleLine=true
                filters=arrayOf(android.text.InputFilter.LengthFilter(24))
            }
            android.app.AlertDialog.Builder(this)
                .setTitle("Name on shared screens")
                .setMessage("Use a short nickname. Anyone using the screen can see it. Reconnect to update the name.")
                .setView(field).setNegativeButton("Cancel",null)
                .setPositiveButton("Save"){_,_->
                    prefs.edit().putString("phoneName",phoneLabel(field.text.toString())).apply()
                    nameButton.text="Phone name · "+phoneName()
                }.show()
        }
        label("On the screen, open Devices. Choose Pair new phone for first use. To switch, select this phone on the screen. If the service has stopped, tap Reconnect here.",14)
        label("Notification access finds media sessions. Your screen receives music details, local cover art, time and battery. Optional Google Maps directions use navigation notification text. Optional cover fallback uses only the matching media notification icon. Audio stays on your phone’s selected output.",15)
        button("1   Allow Bluetooth and service alerts"){
            requestPermissions(permissions()+if(Build.VERSION.SDK_INT>=33)arrayOf(POST_NOTIFICATIONS) else emptyArray(),1)
        }
        button("2   Open notification access"){startActivity(Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS))}
        button("3   Scan for DriveLink · 15 seconds"){scan()}
        devices=row().apply{orientation=LinearLayout.VERTICAL}
        val actions=row()
        button("Reconnect",actions){prefs.getString("mac",null)?.let{connect(it)}?:Hub.note("Scan to pair first")}
        button("Stop",actions){stopScan();stopService(Intent(this,Link::class.java))}
        button("Forget",actions){
            stopScan();stopService(Intent(this,Link::class.java))
            prefs.edit().remove("mac").apply()
            startActivity(Intent(Settings.ACTION_BLUETOOTH_SETTINGS))
        }
        label("To forget completely, unpair in Android Bluetooth settings and use Devices → Forget → Confirm on the screen.",14)
        for((key,title) in listOf("retry" to "Stay available for phone switching","art" to "Send embedded and local artwork","icon" to "Try matching media notification artwork","nav" to "Show Google Maps directions","demo" to "Demo player · simulated controls")){
            root.addView(CheckBox(this).apply{
                text=title;isChecked=prefs.getBoolean(key,key=="art"||key=="retry")
                setOnCheckedChangeListener{_,on->
                    prefs.edit().putBoolean(key,on).apply()
                    if(key=="nav"||key=="icon")Hub.access?.rescan()
                    media.demo=prefs.getBoolean("demo",false);media.refresh();Hub.changed?.invoke()
                }
            })
        }
        button("Share connection log · no titles or addresses"){
            startActivity(Intent.createChooser(Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT,Hub.events.joinToString("\n")),"Share log"))
        }
    }
    fun showState(){
        val s=media.state()
        val a=s.getJSONArray("actions")
        song.text=listOf("label","title","artist","playback").filterNot{s.isNull(it)}.joinToString("  ·  "){s.getString(it)}+"\n"+
            (if(a.length()==0)"No controls available" else (0 until a.length()).joinToString(" · "){a.getString(it).lowercase()})
        controls.forEach{(op,b)->b.isEnabled=(0 until a.length()).any{a.getString(it)==op}}
        preview.setImageBitmap(Hub.preview)
        preview.visibility=if(Hub.preview==null)View.GONE else View.VISIBLE
        artLine.text="Cover · "+Hub.artStatus.ifBlank{"Connect the screen to test artwork"}
        status.text=Hub.status+"\nBluetooth permission "+(if(ready())"on" else "off")+"  ·  Media access "+(if(Hub.allowed)"on" else "off")
    }
    val tick=object:Runnable{
        override fun run(){
            if(media.watching!=(Hub.allowed&&!media.demo))media.refresh()
            showState();main.postDelayed(this,1000)
        }
    }
    override fun onStart(){super.onStart();media.demo=prefs.getBoolean("demo",false);media.refresh();tick.run()}
    override fun onStop(){main.removeCallbacksAndMessages(null);stopScan();media.close();super.onStop()}
    fun connect(mac:String,pair:Boolean=false){
        stopScan()
        if(!ready()){Hub.note("Grant Bluetooth permission first");return}
        startForegroundService(Intent(this,Link::class.java).putExtra("mac",mac).putExtra("pair",pair))
    }
    val callback=object:ScanCallback(){
        override fun onScanFailed(code:Int){scanning=false;Hub.note("Scan failed")}
        override fun onScanResult(type:Int,result:ScanResult){
            val mac=result.device.address
            if(!scanning||!seen.add(mac)||!ready())return
            button("Pair DriveLink · "+mac.takeLast(5),devices){
                stopScan()
                if(!ready()){Hub.note("Grant Bluetooth permission first");return@button}
                if(result.device.bondState!=BluetoothDevice.BOND_BONDED){
                    connect(mac,pair=true)
                }else{
                    android.app.AlertDialog.Builder(this@MainActivity)
                        .setTitle("Already paired in Android")
                        .setMessage("Reconnect without a code if the screen still remembers this phone. For a new code, unpair DriveLink in Bluetooth settings, forget this phone on the screen, then select Pair new phone and scan again.")
                        .setPositiveButton("Reconnect"){_,_->connect(mac)}
                        .setNegativeButton("Bluetooth settings"){_,_->
                            stopService(Intent(this@MainActivity,Link::class.java))
                            startActivity(Intent(Settings.ACTION_BLUETOOTH_SETTINGS))
                        }
                        .setNeutralButton("Cancel",null).show()
                }
            }
        }
    }
    fun stopScan(){
        if(scanning){scanning=false;runCatching{adapter.bluetoothLeScanner?.stopScan(callback)};Hub.note("Scan complete")}
    }
    fun scan(){
        stopScan();devices.removeAllViews();seen.clear()
        if(!ready()){Hub.note("Grant Bluetooth permission first");return}
        runCatching{
            val scanner=adapter.bluetoothLeScanner?:error("off")
            scanning=true
            scanner.startScan(listOf(ScanFilter.Builder().setServiceUuid(ParcelUuid(serviceId)).build()),ScanSettings.Builder().build(),callback)
            Hub.note("Scanning…");main.postDelayed({stopScan()},15000)
        }.onFailure{scanning=false;Hub.note("Enable Bluetooth and check permissions")}
    }
}
