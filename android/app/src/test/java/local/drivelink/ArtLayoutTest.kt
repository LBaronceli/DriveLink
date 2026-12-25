package local.drivelink
import org.junit.Assert.*
import org.junit.Test

class ArtLayoutTest {
    @Test fun proportions(){
        assertEquals(ArtSize(112,112),fitArt(512,512,true))
        assertEquals(ArtSize(144,81),fitArt(1920,1080,true))
        assertEquals(ArtSize(63,112),fitArt(1080,1920,true))
        assertEquals(ArtSize(96,54),fitArt(1920,1080,false))
        assertEquals(ArtSize(144,1),fitArt(8192,1,true))
        for(w in 1..500 step 7)for(h in 1..500 step 5){
            val out=fitArt(w,h,true)
            assertTrue(out.width in 1..144&&out.height in 1..112&&out.bytes<=ART_LIMIT)
            assertTrue(out.width==144||out.height==112)
        }
    }
    @Test fun trimOnlyBalancedBlankBands(){
        fun test(x:Int,y:Int)=IntArray(10000){if(it%100 in x until 100-x&&it/100 in y until 100-y)-1 else 0xff000000.toInt()}
        assertEquals(Margins(0,12),blankMargins(test(0,12),100,100))
        assertEquals(Margins(22,0),blankMargins(test(22,0),100,100))
        assertEquals(Margins(),blankMargins(test(0,0),100,100))
        assertEquals(Margins(),blankMargins(IntArray(10000),100,100))
        assertEquals(Margins(),blankMargins(test(0,12).apply{this[0]=-1},100,100))
        assertEquals(Margins(),blankMargins(test(3,8),100,100))
    }
    @Test fun oddWidthRowsWithoutPadding(){
        val row=intArrayOf(0xff0000,0x00ff00,0x0000ff)
        val expected=byteArrayOf(0,-8,-32,7,31,0)
        assertArrayEquals(expected+expected,pack565(row+row))
    }
}
