package com.qxrexweisee.coinquest.network

import com.esotericsoftware.kryonet.Client
import com.esotericsoftware.kryonet.Connection
import com.esotericsoftware.kryonet.Listener
import java.io.Closeable
import java.util.concurrent.ConcurrentLinkedQueue
import java.util.concurrent.Executors
import java.util.concurrent.atomic.AtomicBoolean

/** Сетевой клиент. Все входящие пакеты складываются в очередь для обработки из render(). */
class GameClient : Closeable {
    private val client = Client()
    private val incoming = ConcurrentLinkedQueue<Any>()
    private val connector = Executors.newSingleThreadExecutor { runnable ->
        Thread(runnable, "CoinQuest-Network-Connector").apply { isDaemon = true }
    }
    private val connecting = AtomicBoolean(false)
    @Volatile private var connected = false

    init {
        registerPackets(client.kryo)
        client.addListener(object : Listener() {
            override fun connected(connection: Connection) {
                connected = true
                client.sendTCP(JoinPacket().apply { playerName = "CoinQuest Player" })
                incoming.add(ConnectionStatus("Connected"))
            }

            override fun received(connection: Connection, obj: Any) {
                incoming.add(obj)
            }

            override fun disconnected(connection: Connection) {
                connected = false
                incoming.add(ConnectionStatus("Disconnected"))
            }
        })
    }

    fun connect(host: String, onError: (String) -> Unit = {}) {
        if (!connecting.compareAndSet(false, true)) return
        client.start()
        connector.execute {
            try {
                client.connect(5000, host, GameServer.DEFAULT_TCP_PORT, GameServer.DEFAULT_UDP_PORT)
            } catch (error: Exception) {
                connecting.set(false)
                onError(error.message ?: "Connection failed")
                incoming.add(ConnectionStatus("Connection failed"))
            }
        }
    }

    fun poll(): Any? = incoming.poll()

    fun sendMove(x: Float, y: Float, velocityX: Float, velocityY: Float) {
        if (!connected) return
        client.sendUDP(MovePacket().apply {
            this.x = x
            this.y = y
            this.velocityX = velocityX
            this.velocityY = velocityY
        })
    }

    fun isConnected(): Boolean = connected

    override fun close() {
        connected = false
        connector.shutdownNow()
        client.stop()
        incoming.clear()
    }

    data class ConnectionStatus(val message: String)
}
