package local.drivelink

import java.text.Normalizer

// The screen's standard font covers printable ASCII. Names are display
// labels only. They never participate in Bluetooth authorization.
fun phoneLabel(value:String):String =
    Normalizer.normalize(value,Normalizer.Form.NFD)
        .replace(Regex("\\p{M}+"),"")
        .map{if(it in ' '..'~')it else ' '}.joinToString("")
        .trim().replace(Regex(" +")," ").take(24).trimEnd()
