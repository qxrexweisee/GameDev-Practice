package com.qxrexweisee.coinquest.network

/** Пакеты протокола CoinQuest. Поля оставлены изменяемыми для KryoNet. */
class JoinPacket {
    @JvmField var playerName: String = "Player"
}

class WelcomePacket {
    @JvmField var playerId: Int = -1
    @JvmField var spawnX: Float = 2f
    @JvmField var spawnY: Float = 3f
}

class MovePacket {
    @JvmField var x: Float = 0f
    @JvmField var y: Float = 0f
    @JvmField var velocityX: Float = 0f
    @JvmField var velocityY: Float = 0f
}

class PlayerStatePacket {
    @JvmField var playerId: Int = -1
    @JvmField var x: Float = 0f
    @JvmField var y: Float = 0f
}

class PlayerLeftPacket {
    @JvmField var playerId: Int = -1
}

internal fun registerPackets(endpoint: com.esotericsoftware.kryo.Kryo) {
    endpoint.register(JoinPacket::class.java)
    endpoint.register(WelcomePacket::class.java)
    endpoint.register(MovePacket::class.java)
    endpoint.register(PlayerStatePacket::class.java)
    endpoint.register(PlayerLeftPacket::class.java)
}
