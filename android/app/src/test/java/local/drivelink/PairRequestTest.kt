package local.drivelink

import org.junit.Assert.assertEquals
import org.junit.Test

class PairRequestTest {
    @Test fun explicitPairAfterUnpair(){
        val request=PairRequest(true)
        assertEquals(PairDecision.PAIR,request.next(false))
        assertEquals(PairDecision.STOP,request.next(false))
    }
    @Test fun existingBondAndLaterLoss(){
        for(explicit in listOf(true,false)){
            val request=PairRequest(explicit)
            assertEquals(PairDecision.CONNECT,request.next(true))
            assertEquals(PairDecision.STOP,request.next(false))
        }
    }
    @Test fun reconnectNeverPairs(){
        assertEquals(PairDecision.STOP,PairRequest(false).next(false))
    }
}
