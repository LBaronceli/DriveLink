package local.drivelink

enum class PairDecision { CONNECT, PAIR, STOP }

// Only a scan-result tap may start pairing, and only on its first attempt.
// A cached screen address is not evidence of an Android bond.
class PairRequest(private var explicit:Boolean){
    fun next(bonded:Boolean):PairDecision{
        val allowed=explicit
        explicit=false
        return when{
            bonded->PairDecision.CONNECT
            allowed->PairDecision.PAIR
            else->PairDecision.STOP
        }
    }
}
