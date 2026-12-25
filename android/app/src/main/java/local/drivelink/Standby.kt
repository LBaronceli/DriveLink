package local.drivelink

// A manual tap always starts a direct request. While the other phone owns
// the screen, let Android watch for advertisements. Periodically try direct
// again for phones whose background scans are delayed.
class Standby {
    var background=false
        private set
    private var failures=0
    fun afterAttempt(connected:Boolean):Long {
        failures=if(connected)0 else minOf(failures+1,3)
        background=connected||!background
        return if(connected)2L else 1L shl failures
    }
}
