package local.drivelink

import org.junit.Assert.*
import org.junit.Test

class CoverPolicyTest {
    @Test fun titleMatch(){
        assertTrue(titleMatches("\u200eSONG\u00a0 name ",listOf("Song Name")))
        assertFalse(titleMatches("Song Name (live)",listOf("Song Name")))
        assertFalse(titleMatches("",listOf("")))
    }
    @Test fun sendOnlyAfterMatchingAnnouncement(){
        assertFalse(canSendCover(0,1,"a","a"))
        assertFalse(canSendCover(1,2,"a","a"))
        assertFalse(canSendCover(1,1,"b","a"))
        assertTrue(canSendCover(2,2,"b","b"))
    }
}
