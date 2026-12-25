package local.drivelink

// Some media notifications contain bidi controls, non-breaking spaces or
// a different capitalization of the title. Never match on package alone.
private fun normalizedTitle(s:String)=s.replace(Regex("[\\u200b-\\u200f\\u202a-\\u202e\\u2066-\\u2069]"),"")
    .replace(Regex("[\\s\\p{Z}]+")," ").trim().lowercase()
fun titleMatches(title:String,candidates:List<String>):Boolean{
    val expected=normalizedTitle(title)
    return expected.isNotEmpty()&&candidates.any{normalizedTitle(it)==expected}
}
fun canSendCover(announced:Int,transfer:Int,active:String,track:String)=
    announced>0&&announced==transfer&&active.isNotEmpty()&&active==track
