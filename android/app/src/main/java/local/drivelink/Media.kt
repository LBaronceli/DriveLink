package local.drivelink

import android.content.*
import android.media.*
import android.media.session.*
import android.media.session.PlaybackState as P
import android.os.*
import android.service.notification.NotificationListenerService
import org.json.*
import java.util.UUID
import kotlin.math.*

object Hub {
    var access:Access?=null
    var instruction:String?=null
    var detail:String?=null
    var artStatus=""
    var preview:android.graphics.Bitmap?=null
    var reload=0
    var iconVersion=0
    val icons=linkedMapOf<String,CoverIcon>()
    var allowed=false
    var changed:(()->Unit)?=null
    var status="Disconnected"
    val events=ArrayDeque<String>()
    fun note(s:String){
        status=s
        if(events.size>=32) events.removeFirst()
        events.addLast(s)
    }
}
fun String.short(max:Int=160):String {
    var s=take(max)
    while(s.toByteArray().size>max || s.lastOrNull()?.isHighSurrogate()==true) s=s.dropLast(1)
    return s
}
fun JSONObject.field(key:String,value:Any?)=put(key,value?:JSONObject.NULL)
fun source(pkg:String)=when(pkg){
    "com.google.android.apps.youtube.music"->"YouTube Music"
    "com.google.android.youtube"->"YouTube"
    "com.spotify.music"->"Spotify"
    ""->"No player"
    else->pkg.substringAfterLast('.').short(32)
}
class Media(val ctx:Context,val update:()->Unit) {
    val manager=ctx.getSystemService(MediaSessionManager::class.java)
    val audio=ctx.getSystemService(AudioManager::class.java)
    val handler=Handler(Looper.getMainLooper())
    val component=ComponentName(ctx,Access::class.java)
    val players=linkedMapOf<MediaSession.Token,MediaController>()
    var active:MediaController?=null
    var watching=false
    var demo=false
    companion object {
        var playing=false
        var start=0L
        var pos=0L
    }
    var seq=0
    var identity=""
    var track=""
    var session=""
    var artRevision=0
    var metadata:MediaMetadata?=null
    val callback=object:MediaController.Callback(){
        override fun onMetadataChanged(metadata:MediaMetadata?){artRevision++;choose()}
        override fun onPlaybackStateChanged(state:P?)=choose()
        override fun onQueueChanged(queue:MutableList<MediaSession.QueueItem>?){artRevision++;choose()}
        override fun onSessionDestroyed(){ handler.post{ refresh() } }
    }
    val listener=MediaSessionManager.OnActiveSessionsChangedListener{ refresh() }
    fun close(){
        if(watching) runCatching{ manager.removeOnActiveSessionsChangedListener(listener) }
        watching=false
        players.values.forEach{ it.unregisterCallback(callback) }
        players.clear()
        choose()
    }
    fun refresh(){
        if(!Hub.allowed || demo) return close()
        try {
            if(!watching) manager.addOnActiveSessionsChangedListener(listener,component,handler)
            watching=true
            val all=manager.getActiveSessions(component)
            players.keys.toList().filter { t->all.none{it.sessionToken==t} }.forEach{
                players.remove(it)?.unregisterCallback(callback)
            }
            all.forEach { c-> players.getOrPut(c.sessionToken){ c.apply{registerCallback(callback,handler)} } }
            choose()
        } catch(_:SecurityException){ close() }
    }
    fun choose(){
        val list=players.values
        val pinned=ctx.prefs.getString("player",null)
        val chosen=if(pinned!=null)list.firstOrNull{it.packageName==pinned} else list.filter{it.playbackState?.state==P.STATE_PLAYING}
            .maxByOrNull{it.playbackState?.lastPositionUpdateTime?:0}
            ?:active?.takeIf{it in list}?:list.firstOrNull()
        if(chosen!=active || (demo && session!="demo")){
            active=chosen
            session=if(demo)"demo" else chosen?.let{UUID.randomUUID().toString()}.orEmpty()
            identity=""
        }
        if(!demo && chosen==null) session=""
        update()
    }
    fun currentQueueArt(titles:List<String>):MediaDescription?{
        val c=active?:return null
        val id=c.playbackState?.activeQueueItemId?:return null
        if(id==MediaSession.QueueItem.UNKNOWN_ID.toLong())return null
        val description=c.queue?.firstOrNull{it.queueId==id}?.description?:return null
        val mediaId=metadata?.getString(MediaMetadata.METADATA_KEY_MEDIA_ID)
        if(!mediaId.isNullOrBlank()&&!description.mediaId.isNullOrBlank())
            return description.takeIf{it.mediaId==mediaId}
        return description.takeIf{titleMatches(it.title?.toString().orEmpty(),titles)}
    }
    fun state():JSONObject {
        val c=active
        val m=c?.metadata
        metadata=m
        fun meta(vararg keys:String)=keys.firstNotNullOfOrNull{m?.getText("android.media.metadata."+it)?.toString()?.takeIf(String::isNotBlank)?.short()}
        val title=if(demo)"Morning drive" else meta("DISPLAY_TITLE","TITLE")
        val artist=if(demo)"DriveLink demo" else meta("ARTIST","ALBUM_ARTIST","DISPLAY_SUBTITLE")
        val p=c?.playbackState
        val duration=if(demo)180000L else m?.getLong(MediaMetadata.METADATA_KEY_DURATION)?.takeIf{it>0}
        val key=JSONArray(listOf(session,meta("MEDIA_ID"),title,artist,duration,p?.activeQueueItemId)).toString()
        if(key!=identity){identity=key; track=if(session.isEmpty())"" else UUID.randomUUID().toString()}
        val running=if(demo)playing else p?.state==P.STATE_PLAYING
        val now=SystemClock.elapsedRealtime()
        val speed=if(demo)1f else p?.playbackSpeed?.takeIf{it.isFinite()}?:0f
        val position=if(demo)(pos+if(playing)now-start else 0)%180000 else
            p?.position?.takeIf{it>=0}?.let{
                val dt=if(running && p.lastPositionUpdateTime in 1..now) now-p.lastPositionUpdateTime else 0L
                (it+(dt*speed).toLong()).coerceIn(0,duration?:Long.MAX_VALUE)
            }
        val ops=mutableListOf<String>()
        fun has(flag:Long)=demo || ((p?.actions?:0L) and flag)!=0L
        if(running && (has(P.ACTION_PAUSE)||has(P.ACTION_PLAY_PAUSE))) ops+="PAUSE"
        if(!running && (demo||p?.state==P.STATE_PAUSED||p?.state==P.STATE_STOPPED) && (has(P.ACTION_PLAY)||has(P.ACTION_PLAY_PAUSE))) ops+="PLAY"
        if(!demo && has(P.ACTION_SKIP_TO_NEXT)) ops+="NEXT"
        if(!demo && has(P.ACTION_SKIP_TO_PREVIOUS)) ops+="PREVIOUS"
        if(has(P.ACTION_SEEK_TO)&&duration!=null && position!=null) ops+=listOf("SEEK_MS","SEEK_REL_MS")
        val vol=c!=null && !audio.isVolumeFixed && c.playbackInfo?.playbackType==MediaController.PlaybackInfo.PLAYBACK_TYPE_LOCAL
        if(vol)ops+=listOf("VOL_UP","VOL_DOWN","SET_VOLUME")
        val pkg=if(demo)"Demo" else c?.packageName.orEmpty()
        return JSONObject().put("session_id",session).put("track_id",track).put("source",pkg).put("label",source(pkg))
            .field("title",title).field("artist",artist).field("album",meta("ALBUM"))
            .put("playback",when{running->"PLAYING";demo||p?.state==P.STATE_PAUSED->"PAUSED";p?.state==P.STATE_BUFFERING->"BUFFERING";else->"STOPPED"})
            .field("position_ms",position).field("duration_ms",duration).put("speed",speed.toDouble()).put("actions",JSONArray(ops))
            .field("is_live",null).field("art_id",null).put("state_seq",++seq)
            .field("volume",if(vol)audio.getStreamVolume(3) else null).field("max_volume",if(vol)audio.getStreamMaxVolume(3) else null)
    }
    fun dispatch(command:JSONObject):String {
        refresh()
        val s=state()
        if(session.isEmpty())return "no_session"
        if(command.optString("session_id")!=session||command.optString("track_id")!=track)return "rejected"
        val op=command.optString("operation")
        val a=s.getJSONArray("actions")
        if((0 until a.length()).none{a.getString(it)==op})return "unsupported"
        val value=when(val v=command.opt("value")){is Int->v.toLong();is Long->v;else->Long.MIN_VALUE}
        val controls=active?.transportControls
        if(demo){pos=s.getLong("position_ms");start=SystemClock.elapsedRealtime()}
        when(op){
            "PLAY"->if(demo){playing=true;start=SystemClock.elapsedRealtime()}else controls?.play()
            "PAUSE"->if(demo)playing=false else controls?.pause()
            "NEXT"->controls?.skipToNext()
            "PREVIOUS"->controls?.skipToPrevious()
            "SEEK_MS","SEEK_REL_MS"->{
                val d=s.getLong("duration_ms")
                val dest=if(op=="SEEK_MS")value else {
                    if(value!=10000L&&value!=-10000L)return "rejected"
                    (s.getLong("position_ms")+value).coerceIn(0,d)
                }
                if(dest !in 0..d)return "rejected"
                if(demo){pos=dest;start=SystemClock.elapsedRealtime()}else controls?.seekTo(dest)
            }
            "SET_VOLUME"->{
                if(value !in 0..s.getLong("max_volume"))return "rejected"
                audio.setStreamVolume(3,value.toInt(),0)
            }
            else->audio.adjustStreamVolume(3,if(op=="VOL_UP")1 else -1,0)
        }
        return "accepted"
    }
}
