package local.drivelink

import org.junit.Assert.assertEquals
import org.junit.Test

class PhoneNameTest {
    @Test fun names(){
        assertEquals("Jose S23",phoneLabel("  José\n S23 "))
        assertEquals("x".repeat(24),phoneLabel("x".repeat(40)))
        assertEquals("",phoneLabel("📱"))
        assertEquals("Sam's phone",phoneLabel("Sam's phone"))
    }
}
