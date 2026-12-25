@file:Suppress("DEPRECATION")
package local.drivelink

import android.annotation.SuppressLint
import android.app.*
import android.bluetooth.*
import android.content.*
import android.graphics.*
import android.os.*
import kotlinx.coroutines.*
import kotlinx.coroutines.channels.Channel
import org.json.JSONObject
import java.util.UUID
import java.util.zip.CRC32

@SuppressLint("MissingPermission")
class Link:Service(){
    val scope=CoroutineScope(SupervisorJob()+Dispatchers.Main.immediate)
    var job:Job?=null
    private var pairingHint:String?=null
    override fun onBind(intent:Intent)=null
    override fun onStartCommand(intent:Intent?,flags:Int,id:Int):Int{
        val mac=intent?.getStringExtra("mac")
        if(mac==null||!ready()){stopSelf();return START_NOT_STICKY}
        getSystemService(NotificationManager::class.java).createNotificationChannel(
            NotificationChannel("remote","Screen connection",NotificationManager.IMPORTANCE_LOW))
        val stop=PendingIntent.getService(this,0,Intent(this,Link::class.java),PendingIntent.FLAG_IMMUTABLE)
        startForeground(7,Notification.Builder(this,"remote").setSmallIcon(android.R.drawable.ic_media_play)
            .setContentTitle("DriveLink remote").setContentText("Screen connection service active")
            .addAction(android.R.drawable.ic_delete,"Stop",stop).build())
        job?.cancel()
        pairingHint=null
        val request=PairRequest(intent.getBooleanExtra("pair",false))
        job=scope.launch{
            val retry=Standby()
            while(isActive&&ready()){
                val peer=Peer()
                try{
                    peer.run(mac,request,retry.background)
                }catch(e:CancellationException){if(!isActive)throw e;Hub.note("Connection timed out")}
                catch(_:SecurityException){Hub.note("Check permissions");break}
                catch(_:Exception){Hub.note("Screen unavailable")}
                finally{peer.close()}
                if(peer.pairingFailed){
                    pairingHint="Pairing needed. Forget this phone on the screen, tap Pair new phone, then scan again."
                    break
                }
                if(!prefs.getBoolean("retry",true)||prefs.getString("mac",null)!=mac)break
                val wait=retry.afterAttempt(peer.hello)
                Hub.note("Waiting for screen · retry in "+wait+"s")
                delay(wait*1000)
            }
            stopSelfResult(id)
        }
        return START_NOT_STICKY
    }
    override fun onDestroy(){scope.cancel();Hub.note(pairingHint?:"Disconnected");super.onDestroy()}

    inner class Peer:BluetoothGattCallback(){
        var g:BluetoothGatt?=null
        val events=Channel<Int>(16)
        val incoming=Channel<ByteArray>(64)
        val reader=Reader()
        var hello=false
        var pairingFailed=false
        @Volatile var mtu=23
        var serial=0
        var lastCommand=0L
        var lastTap=-1000L
        var dirty=false
        val media=Media(this@Link){dirty=true}
        lateinit var rx:BluetoothGattCharacteristic
        fun close(){
            if(Hub.changed===refresh){Hub.changed=null;Hub.artStatus="";Hub.preview=null}
            media.close()
            runCatching{g?.disconnect()};runCatching{g?.close()}
        }
        val refresh:()->Unit={
            media.demo=prefs.getBoolean("demo",false)
            media.refresh()
        }
        fun done(ok:Boolean,event:Int){if(!ok||!events.trySend(event).isSuccess)events.close()}
        override fun onConnectionStateChange(gatt:BluetoothGatt,status:Int,newState:Int){
            done(status==0&&newState==BluetoothProfile.STATE_CONNECTED,1)
        }
        override fun onServicesDiscovered(gatt:BluetoothGatt,status:Int)=done(status==0,2)
        override fun onDescriptorWrite(gatt:BluetoothGatt,d:BluetoothGattDescriptor,status:Int)=done(status==0,3)
        override fun onMtuChanged(gatt:BluetoothGatt,size:Int,status:Int){
            if(status==0)mtu=size.coerceIn(23,517)
            events.trySend(4)
        }
        override fun onCharacteristicWrite(gatt:BluetoothGatt,c:BluetoothGattCharacteristic,status:Int)=done(status==0,5)
        override fun onCharacteristicChanged(gatt:BluetoothGatt,c:BluetoothGattCharacteristic){
            if(c.uuid==uuid(3)&&!incoming.trySend(c.value.clone()).isSuccess)events.close()
        }
        fun uuid(i:Int)=UUID.fromString(serviceId.toString().replaceFirst("0001","000"+i))
        suspend fun await(n:Int,timeout:Long=12000L)=withTimeout(timeout){
            while(true){
                val event=events.receive()
                if(event==n)break
                check(event==4)
            }
        }
        suspend fun send(type:Int,body:ByteArray){
            for(part in frames(type,++serial,body,mtu)){
                rx.value=part
                check(g!!.writeCharacteristic(rx));await(5)
            }
        }
        suspend fun send(type:Int,obj:JSONObject)=send(type,obj.toString().toByteArray())
        suspend fun receive(){
            repeat(64){
                val bytes=incoming.tryReceive().getOrNull()?:return
                val now=SystemClock.elapsedRealtime()
                val (type,data)=reader.read(bytes,now)?:return@repeat
                val msg=JSONObject(data.toString(Charsets.UTF_8))
                if(!hello){
                    check(type==1&&msg.getInt("version")==1)
                    hello=true;canArt=msg.optInt("max_image")>=18432
                    val caps=msg.optJSONArray("capabilities")
                    adaptive=msg.optInt("max_image")>=ART_LIMIT && caps!=null &&
                        (0 until caps.length()).any{caps.optString(it)=="art_fit"}
                    Hub.note("Connected");dirty=true
                }else when(type){
                    3->{
                        val id=msg.getLong("command_id")
                        if(id<=lastCommand || id>Int.MAX_VALUE)return@repeat
                        lastCommand=id
                        val status=if(now-lastTap<150)"rejected" else runCatching{media.dispatch(msg)}.getOrDefault("error")
                        lastTap=now
                        send(4,JSONObject().put("command_id",id).put("status",status))
                        dirty=true
                    }
                    8->if(msg.optInt("transfer_id")==transfer){
                        if(msg.optBoolean("success")){Hub.artStatus="Received by screen · $origin";waitingSince=0}
                        else {failure=msg.optString("reason");retryArt()}
                    }
                    9->dirty=true
                }
            }
        }
        var adaptive=false
        var dimensions=ArtSize(96,96)
        var canArt=false
        var art:ByteArray?=null
        var artTrack=""
        var observed=""
        var origin=""
        var offset=-1
        var transfer=0
        var checksum=0L
        var encode:Job?=null
        var waitingSince=0L
        var retried=false
        var announced=0
        var reload=0
        var nextProbe=0L
        var probes=0
        var failure=""
        fun retryArt(){
            waitingSince=0
            if(art==null||retried){Hub.artStatus="Transfer failed · "+failure.ifBlank{"no acknowledgement"};return}
            retried=true;offset=-1;transfer++;dirty=true
            Hub.artStatus="Retrying"
        }
        fun prepare(s:JSONObject,owner:CoroutineScope){
            val enabled=canArt&&prefs.getBoolean("art",true)
            val track=if(enabled)media.track else ""
            val key="$track/${media.artRevision}/${Hub.iconVersion}/${Hub.reload}"
            if(artTrack!=track||reload!=Hub.reload){
                reload=Hub.reload;Hub.preview=null;observed="";probes=0;nextProbe=0;announced=0
                encode?.cancel();artTrack=track;art=null;offset=-1;waitingSince=0
            }
            if(track.isEmpty()){
                observed=""
                Hub.artStatus=when{!canArt->"Screen memory unavailable";!enabled->"Off";else->"Waiting for media"}
                return
            }
            if(key!=observed || (nextProbe!=0L&&SystemClock.elapsedRealtime()>=nextProbe)){
                nextProbe=0
                observed=key
                encode?.cancel()
                val metadata=media.metadata
                val demo=media.demo
                val titles=listOfNotNull(s.optString("title",""),metadata?.getText(android.media.MediaMetadata.METADATA_KEY_TITLE)?.toString())
                    .map{it.short(128)}
                val icon=Hub.icons.values.lastOrNull{
                    it.token==media.active?.sessionToken && it.pkg==media.active?.packageName &&
                        titleMatches(it.title,titles)
                }
                if(art==null)Hub.artStatus="Checking player"
                val queue=if(metadata==null||media.active?.playbackState?.activeQueueItemId==-1L)null else
                    runCatching{media.currentQueueArt(titles)}.getOrNull()
                encode=owner.launch{
                    val result=withContext(Dispatchers.IO){
                        runCatching{localCover(metadata,icon,queue,demo,adaptive)}.getOrNull()
                    }
                    if(key!=observed)return@launch
                    if(result==null){
                        if(art!=null){art=null;Hub.preview=null;waitingSince=0;dirty=true}
                        if(probes<3)nextProbe=SystemClock.elapsedRealtime()+listOf(1200L,3500L,9000L)[probes++]
                        Hub.artStatus=if(!prefs.getBoolean("icon",false))"No image · try media notification artwork" else "No readable image from player"
                    }else{
                        val image=result.second.bitmap
                        val dims=ArtSize(image.width,image.height)
                        if(dims==dimensions && result.second.pixels.contentEquals(art))return@launch
                        dimensions=dims
                        origin=result.first+" · "+dims.width+"×"+dims.height
                        art=result.second.pixels;offset=-1;transfer++;failure=""
                        Hub.preview=image
                        checksum=CRC32().apply{update(result.second.pixels)}.value
                        retried=false;waitingSince=0;dirty=true
                        Hub.artStatus="Sending · $origin"
                    }
                }
            }
            if(art!=null)s.put("art_id","$transfer-$checksum")
        }
        suspend fun chunk(){
            val data=art?:return
            val current=transfer
            when{
                offset<0->{
                    send(5,JSONObject().put("transfer_id",transfer).put("art_id","$transfer-$checksum")
                        .put("track_id",media.track).put("width",dimensions.width).put("height",dimensions.height)
                        .put("size",data.size).put("format","RGB565LE").put("crc32",checksum))
                    if(current==transfer && art===data)offset=0
                }
                offset<data.size->{
                    val body=coverChunk(data,offset,transfer,mtu)
                    val n=body.size-8
                    send(6,body)
                    if(current!=transfer || art!==data)return
                    offset+=n
                    Hub.artStatus="Sending ${offset*100/data.size}% · $origin"
                }
                offset==data.size->{
                    send(7,JSONObject().put("transfer_id",current))
                    if(current==transfer && art===data){offset++;waitingSince=SystemClock.elapsedRealtime()}
                }
            }
        }
        @OptIn(ExperimentalCoroutinesApi::class)
        suspend fun run(mac:String,request:PairRequest,background:Boolean)=coroutineScope{
            val adapter=getSystemService(BluetoothManager::class.java).adapter
            check(adapter.isEnabled)
            val device=adapter.getRemoteDevice(mac)
            val decision=request.next(device.bondState==BluetoothDevice.BOND_BONDED)
            if(decision!=PairDecision.CONNECT){
                pairingFailed=true
                if(decision==PairDecision.STOP)return@coroutineScope
                Hub.note("Enter the screen’s pairing code")
                check(device.bondState==BluetoothDevice.BOND_BONDING||device.createBond())
                withTimeout(60000){
                    delay(500)
                    while(device.bondState!=BluetoothDevice.BOND_BONDED){
                        check(device.bondState==BluetoothDevice.BOND_BONDING)
                        delay(350)
                    }
                }
            }
            pairingFailed=false
            Hub.note(if(background)"Standby · select this phone on the screen" else "Connecting…")
            val client=device.connectGatt(this@Link,background,this@Peer,BluetoothDevice.TRANSPORT_LE)
            g=client;await(1,if(background)30000L else 12000L)
            Hub.note("Starting DriveLink…")
            check(client.discoverServices());await(2)
            val service=client.getService(serviceId)!!
            rx=service.getCharacteristic(uuid(2))!!
            rx.writeType=BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
            val tx=service.getCharacteristic(uuid(3))!!
            check(client.setCharacteristicNotification(tx,true))
            val cccd=tx.getDescriptor(UUID.fromString("00002902-0000-1000-8000-00805f9b34fb"))!!
            cccd.value=BluetoothGattDescriptor.ENABLE_INDICATION_VALUE
            check(client.writeDescriptor(cccd));await(3)
            if(client.requestMtu(517))withTimeoutOrNull(3500){await(4)}
            // Keep the 0.5.0 wire profile for existing displays.
            send(1,JSONObject("""{"version":1,"build":"0.5.0","capabilities":["media","art","art_fit"],"max_image":32256}""")
                .put("device_name",phoneName()))
            withTimeout(10000){while(!hello){receive();delay(20)}}
            prefs.edit().putString("mac",mac).apply()
            Hub.changed=refresh;refresh()
            var next=0L
            var checkVolume=0L
            var volume=-1
            while(isActive){
                check(!events.isClosedForReceive&&ready()&&device.bondState==BluetoothDevice.BOND_BONDED)
                receive()
                val now=SystemClock.elapsedRealtime()
                if(waitingSince!=0L&&now-waitingSince>12000)retryArt()
                if(now>=checkVolume){
                    checkVolume=now+1000
                    val current=media.audio.getStreamVolume(android.media.AudioManager.STREAM_MUSIC)
                    if(volume!=current){volume=current;dirty=true}
                }
                if(dirty||now>=next||(nextProbe!=0L&&now>=nextProbe)){
                    dirty=false
                    val s=media.state()
                    addDashboard(s)
                    prepare(s,this)
                    val sending=if(s.isNull("art_id"))0 else transfer
                    send(2,s)
                    announced=sending
                    next=SystemClock.elapsedRealtime()+if(s.getString("playback")=="PLAYING")1600 else 15000
                }
                // A busy player may update state during every write. Allow one chunk
                // after each state, only for the exact cover announced by that state.
                if(art!=null&&offset<=dimensions.bytes&&canSendCover(announced,transfer,media.track,artTrack))
                    chunk() else delay(25)
            }
        }
    }
}
