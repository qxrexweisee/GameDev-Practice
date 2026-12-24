package com.qxrexweisee.coinquest.network

import com.esotericsoftware.kryo.Kryo
import com.esotericsoftware.kryonet.Connection
import com.esotericsoftware.kryonet.Listener
import com.esotericsoftware.kryonet.Server
import java.io.Closeable
import java.util.concurrent.ConcurrentHashMap

/** Сервер принимает и проверяет координаты, затем рассылает состояние игроков. */
class GameServer(
    private val tcpPort: Int = DEFAULT_TCP_PORT,
    private val udpPort: Int = DEFAULT_UDP_PORT
) : Closeable {

    private data class PlayerState(var x: Float, var y: Float)

    private val server = Server()
    private val players = ConcurrentHashMap<Int, PlayerState>()
    @Volatile private var started = false

    fun start() {
        if (started) return
        registerPackets(server.kryo)
        server.addListener(object : Listener() {
            override fun received(connection: Connection, packet: Any) {
                when (packet) {
                    is JoinPacket -> handleJoin(connection)
                    is MovePacket -> handleMove(connection, packet)
                }
            }

            override fun disconnected(connection: Connection) {
                players.remove(connection.id)
                val left = PlayerLeftPacket().apply { playerId = connection.id }
                server.sendToAllTCP(left)
                println("NETWORK SERVER: player ${connection.id} disconnected")
            }
        })
        server.start()
        server.bind(tcpPort, udpPort)
        started = true
        println("NETWORK SERVER: listening on TCP $tcpPort / UDP $udpPort")
    }

    private fun handleJoin(connection: Connection) {
        val spawnX = if (connection.id % 2 == 0) 4f else 2f
        val spawnY = 3f
        players.putIfAbsent(connection.id, PlayerState(spawnX, spawnY))
        connection.sendTCP(WelcomePacket().apply {
            playerId = connection.id
            this.spawnX = spawnX
            this.spawnY = spawnY
        })
        // Новый игрок должен появиться и у уже подключённых клиентов.
        val newState = PlayerStatePacket().apply {
            playerId = connection.id
            x = spawnX
            y = spawnY
        }
        server.sendToAllTCP(newState)
        // Отправляем новому клиенту состояние всех игроков, которые уже были на сервере.
        players.forEach { (id, state) ->
            if (id != connection.id) {
                connection.sendTCP(PlayerStatePacket().apply {
                    playerId = id
                    x = state.x
                    y = state.y
                })
            }
        }
        println("NETWORK SERVER: player ${connection.id} joined")
    }

    private fun handleMove(connection: Connection, packet: MovePacket) {
        // Простая серверная валидация: запрещаем NaN/Infinity и координаты вне игрового мира.
        if (!packet.x.isFinite() || !packet.y.isFinite()) return
        if (packet.x !in -5f..(40f + 5f) || packet.y !in -5f..(20f + 5f)) return
        if (!packet.velocityX.isFinite() || !packet.velocityY.isFinite()) return
        if (kotlin.math.abs(packet.velocityX) > 12f || kotlin.math.abs(packet.velocityY) > 30f) return

        val state = players[connection.id] ?: return
        state.x = packet.x
        state.y = packet.y
        server.sendToAllUDP(PlayerStatePacket().apply {
            playerId = connection.id
            x = state.x
            y = state.y
        })
    }

    override fun close() {
        if (!started) return
        started = false
        players.clear()
        server.stop()
        println("NETWORK SERVER: stopped")
    }

    companion object {
        const val DEFAULT_TCP_PORT = 54555
        const val DEFAULT_UDP_PORT = 54777
    }
}
