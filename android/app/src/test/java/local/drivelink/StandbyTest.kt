package local.drivelink
import org.junit.Assert.*
import org.junit.Test

class StandbyTest {
    @Test fun directThenWatchWithBoundedFallback(){
        val retry=Standby()
        assertFalse(retry.background)
        repeat(20){
            assertTrue(retry.afterAttempt(false) in 2L..8L)
            assertEquals(it%2==0,retry.background)
        }
        assertEquals(2L,retry.afterAttempt(true))
        assertTrue(retry.background)
        assertEquals(2L,retry.afterAttempt(false))
        assertFalse(retry.background)
        assertFalse(Standby().background)
    }
}
