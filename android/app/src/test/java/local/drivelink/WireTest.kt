package local.drivelink
import org.junit.Test
import org.junit.Assert.*
import java.io.File

class WireTest {
    @Test fun golden(){
        val data=ByteArray(520){it.toByte()}
        val r=Reader()
        val actual=mutableListOf<String>()
        for(mtu in listOf(23,185,247,517)){
            var offset=0
            for(b in frames(6,4660,data,mtu)){
                actual+="$mtu $offset "+b.joinToString(""){"%02x".format(it)}
                offset+=b.size-10
                val result=r.read(b,10)
                if(offset==520)assertArrayEquals(data,result!!.second) else assertNull(result)
            }
        }
        assertEquals(File("../../protocol/vectors.txt").readLines(),actual)
    }
    @Test fun completeCover(){
        for(size in listOf(18432,112*112*2,144*81*2,63*112*2,ART_LIMIT)){
        val data=ByteArray(size){(it*31).toByte()}
        for(mtu in listOf(23,185,247,517)){
            val reader=Reader()
            val image=ByteArray(data.size)
            var pos=0
            while(pos<data.size){
                val packets=frames(6,pos,coverChunk(data,pos,51,mtu),mtu)
                assertTrue(packets.size<=4)
                val bytes=packets.mapNotNull{reader.read(it,100)}.single().second
                val b=java.nio.ByteBuffer.wrap(bytes).order(java.nio.ByteOrder.LITTLE_ENDIAN)
                assertEquals(51,b.int)
                assertEquals(pos,b.int)
                b.get(image,pos,b.remaining())
                pos+=bytes.size-8
            }
            assertArrayEquals(data,image)
        }
        }
    }
    @Test fun malformed(){
        val r=Reader()
        val f=frames(1,1,ByteArray(12),23)
        assertNull(r.read(f.last(),0))
        assertNull(r.read(f.first(),0))
        assertNull(r.read(f.last(),10000))
        assertNull(r.read(f.first(),10001))
        assertNull(r.read(f.last().apply{this[2]=5},10002))
        assertNull(r.read(f.first().apply{this[9]=1},10003))
        assertEquals(0,r.pos)
    }
}
