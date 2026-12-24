package app.nanogram.messenger.core.network

import java.io.ByteArrayOutputStream

class ProtoWriter {
    private val out = ByteArrayOutputStream()

    fun string(field: Int, value: String) {
        if (value.isEmpty()) return
        tag(field, 2)
        val bytes = value.toByteArray(Charsets.UTF_8)
        varint(bytes.size.toLong())
        out.write(bytes)
    }

    fun int64(field: Int, value: Long) {
        if (value == 0L) return
        tag(field, 0)
        varint(value)
    }

    fun int32(field: Int, value: Int) = int64(field, value.toLong())

    fun bool(field: Int, value: Boolean) {
        if (!value) return
        boolPresent(field, true)
    }

    fun boolPresent(field: Int, value: Boolean) {
        tag(field, 0)
        varint(if (value) 1 else 0)
    }

    fun stringPresent(field: Int, value: String) {
        tag(field, 2)
        val bytes = value.toByteArray(Charsets.UTF_8)
        varint(bytes.size.toLong())
        out.write(bytes)
    }

    fun bytes(field: Int, value: ByteArray) {
        if (value.isEmpty()) return
        tag(field, 2)
        varint(value.size.toLong())
        out.write(value)
    }

    fun message(field: Int, nested: ByteArray) {
        if (nested.isEmpty()) return
        tag(field, 2)
        varint(nested.size.toLong())
        out.write(nested)
    }

    fun toByteArray(): ByteArray = out.toByteArray()

    private fun tag(field: Int, wire: Int) = varint(((field shl 3) or wire).toLong())

    private fun varint(value: Long) {
        var v = value
        while (true) {
            if (v and 0x7FL.inv() == 0L) {
                out.write(v.toInt())
                return
            }
            out.write(((v and 0x7F) or 0x80).toInt())
            v = v ushr 7
        }
    }
}

class ProtoReader(private val data: ByteArray) {
    private var i = 0

    fun fields(): Sequence<Field> = sequence {
        while (i < data.size) {
            val key = varint()
            val field = (key ushr 3).toInt()
            when ((key and 7).toInt()) {
                0 -> yield(Field(field, varint = varint()))
                1 -> { i += 8 }
                2 -> {
                    val len = varint().toInt()
                    val slice = data.copyOfRange(i, i + len)
                    i += len
                    yield(Field(field, bytes = slice))
                }
                5 -> { i += 4 }
                else -> return@sequence
            }
        }
    }

    private fun varint(): Long {
        var shift = 0
        var result = 0L
        while (true) {
            val b = data[i++].toInt() and 0xFF
            result = result or ((b and 0x7F).toLong() shl shift)
            if (b and 0x80 == 0) return result
            shift += 7
        }
    }

    data class Field(val number: Int, val varint: Long = 0, val bytes: ByteArray = ByteArray(0)) {
        fun str(): String = bytes.toString(Charsets.UTF_8)
        fun nested() = ProtoReader(bytes)
    }
}
