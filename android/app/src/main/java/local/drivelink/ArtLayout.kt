package local.drivelink

import kotlin.math.roundToInt

data class ArtSize(val width:Int,val height:Int){
    val bytes get()=width*height*2
}
const val ART_LIMIT=144*112*2

fun fitArt(w:Int,h:Int,adaptive:Boolean):ArtSize{
    require(w>0&&h>0)
    val scale=if(adaptive)minOf(144.0/w,112.0/h) else 96.0/maxOf(w,h)
    return ArtSize((w*scale).roundToInt().coerceAtLeast(1),(h*scale).roundToInt().coerceAtLeast(1))
}

// Only discard balanced runs of blank edge lines with a clear boundary.
// Keep dark scenes, isolated borders and ambiguous gradients unchanged.
data class Margins(val x:Int=0,val y:Int=0)
fun blankMargins(rgb:IntArray,w:Int,h:Int):Margins{
    require(rgb.size==w*h)
    if(w<24||h<24)return Margins()
    fun edge(horizontal:Boolean):Int{
        val length=if(horizontal)w else h
        val depth=if(horizontal)h else w
        fun nonBlack(line:Int):Int{
            var count=0
            for(i in 0 until length){
                val color=rgb[if(horizontal)line*w+i else i*w+line]
                if(color ushr 24>16 && ((color shr 16 and 255)>12||
                   (color shr 8 and 255)>12||(color and 255)>12))count++
            }
            return count
        }
        var n=0
        while(n<depth/3&&nonBlack(n)==0&&nonBlack(depth-1-n)==0)n++
        if(n<2||n>=depth/3)return 0
        if(nonBlack(n)<length/5||nonBlack(depth-1-n)<length/5)return 0
        return n
    }
    val x=edge(false);val y=edge(true)
    return if(x>0&&y>0)Margins() else Margins(x,y)
}

// Android bitmaps can pad each row. BLE always uses packed RGB565LE.
fun pack565(pixels:IntArray):ByteArray{
    val data=ByteArray(pixels.size*2)
    pixels.forEachIndexed{i,c->
        val p=((c ushr 8) and 0xf800) or ((c ushr 5) and 0x07e0) or ((c ushr 3) and 31)
        data[2*i]=p.toByte();data[2*i+1]=(p ushr 8).toByte()
    }
    return data
}
