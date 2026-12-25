package local.drivelink

import java.nio.*

fun le(n:Int):ByteBuffer=ByteBuffer.allocate(n).order(ByteOrder.LITTLE_ENDIAN)
fun limit(type:Int)=when(type){2->4096;in 1..9->1024;else->0}
fun frames(type:Int,id:Int,data:ByteArray,mtu:Int):List<ByteArray>{
    require(data.size in 1..limit(type) && mtu>=23)
    val size=minOf(512,mtu-3)-10
    return (data.indices step size).map{
        val n=minOf(size,data.size-it)
        le(n+10).put(1).put(type.toByte()).putShort(id.toShort()).putShort(it.toShort())
            .putInt(data.size).put(data,it,n).array()
    }
}
class Reader {
    var last=0L
    var pos=0
    var type=0
    var id=0
    var body=ByteArray(0)
    fun read(bytes:ByteArray,now:Long):Pair<Int,ByteArray>?{
        if(now-last>=10000)pos=0
        last=now
        val b=ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN)
        if(bytes.size !in 11..512||b.get().toInt()!=1){pos=0;return null}
        val t=b.get().toInt()
        val i=b.short.toInt()
        val offset=b.short.toInt()
        val total=b.int
        if(total !in 1..limit(t)||offset!=pos||b.remaining()>total-pos||
            (pos!=0 && (i!=id||t!=type||total!=body.size))){pos=0;return null}
        if(pos==0){id=i;type=t;body=ByteArray(total)}
        val n=b.remaining()
        b.get(body,pos,n);pos+=n
        if(pos!=total)return null
        pos=0
        return type to body
    }
}

fun coverChunk(data:ByteArray,offset:Int,id:Int,mtu:Int):ByteArray{
    require(offset in data.indices && mtu>=23)
    val n=minOf(data.size-offset,(minOf(mtu-3,512)-10)*4-8,1016)
    return le(n+8).putInt(id).putInt(offset).put(data,offset,n).array()
}
