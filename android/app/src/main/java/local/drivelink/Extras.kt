@file:Suppress("DEPRECATION")
package local.drivelink

import android.app.Notification as N
import android.content.*
import android.graphics.*
import android.graphics.drawable.BitmapDrawable
import android.media.MediaMetadata
import android.media.session.MediaSession
import android.net.Uri
import android.os.BatteryManager
import android.service.notification.*
import org.json.JSONObject
import java.util.TimeZone

class Access : NotificationListenerService() {
    private var directionsKey=""
    override fun onListenerConnected() {
        Hub.allowed=true
        Hub.access=this
        rescan()
        Hub.changed?.invoke()
    }
    override fun onListenerDisconnected() {
        Hub.allowed=false
        Hub.access=null
        reset()
        Hub.changed?.invoke()
    }
    override fun onDestroy(){
        if(Hub.access===this)onListenerDisconnected()
        super.onDestroy()
    }
    private fun reset(){
        directionsKey=""
        Hub.instruction=null
        Hub.detail=null
        Hub.icons.clear()
        Hub.iconVersion++
    }
    fun rescan(){
        reset()
        if(prefs.getBoolean("nav",false)||prefs.getBoolean("icon",false))
            runCatching{activeNotifications?.forEach{accept(it)}}
    }
    override fun onNotificationPosted(sbn:StatusBarNotification){runCatching{accept(sbn)}}
    private fun accept(sbn:StatusBarNotification){
        val n=sbn.notification
        val extras=n.extras?:return
        fun field(key:String)=extras.getCharSequence(key)?.toString()?.trim()?.short(128)?.takeIf{it.isNotEmpty()}
        if(prefs.getBoolean("nav",false)&&sbn.packageName=="com.google.android.apps.maps"&&n.category==N.CATEGORY_NAVIGATION){
            directionsKey=sbn.key
            Hub.instruction=field(N.EXTRA_TITLE)
            Hub.detail=field(N.EXTRA_TEXT)?:field(N.EXTRA_BIG_TEXT)
            Hub.changed?.invoke()
        }
        if(!prefs.getBoolean("icon",false))return
        val token=extras.getParcelable<MediaSession.Token>(N.EXTRA_MEDIA_SESSION)?:return
        Hub.icons.remove(sbn.key)
        val icon=n.getLargeIcon()?:n.largeIcon?.let{android.graphics.drawable.Icon.createWithBitmap(it)}
        val title=field(N.EXTRA_TITLE)?:field(N.EXTRA_TITLE_BIG)
        if(icon!=null&&title!=null){
            if(Hub.icons.size>=8)Hub.icons.remove(Hub.icons.keys.first())
            Hub.icons[sbn.key]=CoverIcon(sbn.packageName,token,title,icon)
        }
        Hub.iconVersion++
        Hub.changed?.invoke()
    }
    override fun onNotificationRemoved(sbn:StatusBarNotification){
        if(directionsKey==sbn.key){
            directionsKey="";Hub.instruction=null;Hub.detail=null;Hub.changed?.invoke()
        }
        if(Hub.icons.remove(sbn.key)!=null){Hub.iconVersion++;Hub.changed?.invoke()}
    }
}

data class CoverIcon(val pkg:String,val token:MediaSession.Token,val title:String,val image:android.graphics.drawable.Icon)

fun Context.addDashboard(s:JSONObject){
    val now=System.currentTimeMillis()
    val level=getSystemService(BatteryManager::class.java).getIntProperty(BatteryManager.BATTERY_PROPERTY_CAPACITY)
    val nav=prefs.getBoolean("nav",false)&&Hub.allowed
    s.put("local_epoch_s",(now+TimeZone.getDefault().getOffset(now))/1000)
        .field("battery_pct",level.takeIf{it in 0..100})
        .put("nav_enabled",nav)
        .field("nav_title",if(nav) Hub.instruction else null)
        .field("nav_detail",if(nav) Hub.detail else null)
}

data class Cover(val bitmap:Bitmap,val pixels:ByteArray)
fun Context.localCover(m:MediaMetadata?,icon:CoverIcon?,queued:android.media.MediaDescription?,demo:Boolean,adaptive:Boolean):Pair<String,Cover>? {
    fun encode(image:Bitmap):Cover{
        val src=if(image.config==Bitmap.Config.HARDWARE)image.copy(Bitmap.Config.ARGB_8888,false) else image
        val w=src.width;val h=src.height
        val sw=minOf(w,192);val sh=minOf(h,192)
        val sample=Bitmap.createScaledBitmap(src,sw,sh,false)
        val colors=IntArray(sw*sh)
        sample.getPixels(colors,0,sw,0,0,sw,sh)
        val margins=blankMargins(colors,sw,sh)
        val x=margins.x*w/sw;val y=margins.y*h/sh
        val size=fitArt(w-2*x,h-2*y,adaptive)
        val width=if(adaptive)size.width else 96
        val height=if(adaptive)size.height else 96
        val left=(width-size.width)/2;val top=(height-size.height)/2
        val out=Bitmap.createBitmap(width,height,Bitmap.Config.RGB_565)
        val canvas=Canvas(out)
        canvas.drawColor(0xff101116.toInt())
        canvas.drawBitmap(src,Rect(x,y,w-x,h-y),Rect(left,top,left+size.width,top+size.height),Paint(Paint.FILTER_BITMAP_FLAG))
        val pixels=IntArray(width*height)
        out.getPixels(pixels,0,width,0,0,width,height)
        return Cover(out,pack565(pixels))
    }
    if(demo){
        val image=Bitmap.createBitmap(96,96,Bitmap.Config.ARGB_8888)
        val canvas=Canvas(image)
        canvas.drawColor(0xff102939.toInt())
        val paint=Paint(Paint.ANTI_ALIAS_FLAG)
        for(i in 0..6){
            paint.color=if(i%2==0)0xff59ecd4.toInt() else 0xff102939.toInt()
            canvas.drawCircle(48f,48f,42f-6*i,paint)
        }
        return "Demo" to encode(image)
    }
    for(key in listOf("ALBUM_ART","ART","DISPLAY_ICON")){
        val bmp=runCatching{m?.getBitmap("android.media.metadata."+key)}.getOrNull()?:continue
        runCatching{encode(bmp)}.getOrNull()?.let{return "Embedded" to it}
    }
    queued?.iconBitmap?.let{bitmap->
        runCatching{encode(bitmap)}.getOrNull()?.let{return "Queue" to it}
    }
    // Only the active session's matching media notification can reach here.
    if(icon!=null){
        runCatching{
            val drawable=icon.image.loadDrawable(this)?:return@runCatching null
            val dims=fitArt(drawable.intrinsicWidth.coerceAtLeast(1),drawable.intrinsicHeight.coerceAtLeast(1),adaptive)
            val bitmap=(drawable as? BitmapDrawable)?.bitmap?:Bitmap.createBitmap(dims.width,dims.height,Bitmap.Config.ARGB_8888).also{
                drawable.setBounds(0,0,it.width,it.height)
                drawable.draw(Canvas(it))
            }
            encode(bitmap)
        }.getOrNull()?.let{return "Media icon" to it}
    }
    val uris=listOf("ALBUM_ART_URI","ART_URI","DISPLAY_ICON_URI").mapNotNull{
        m?.getText("android.media.metadata."+it)?.toString()?.let(Uri::parse)
    }+listOfNotNull(queued?.iconUri)
    for(uri in uris.distinct()){
        if(uri.scheme!="content")continue
        val bytes=runCatching{
            val options=BitmapFactory.Options().apply{inJustDecodeBounds=true}
            contentResolver.openInputStream(uri)?.use{BitmapFactory.decodeStream(it,null,options)}
            require(options.outWidth in 1..16384&&options.outHeight in 1..16384)
            options.inJustDecodeBounds=false
            while(maxOf(options.outWidth,options.outHeight)/options.inSampleSize.coerceAtLeast(1)>512)
                options.inSampleSize=options.inSampleSize.coerceAtLeast(1)*2
            val bmp=contentResolver.openInputStream(uri)?.use{BitmapFactory.decodeStream(it,null,options)}
            encode(requireNotNull(bmp))
        }.getOrNull()
        if(bytes!=null)return "Local" to bytes
    }
    return null
}
