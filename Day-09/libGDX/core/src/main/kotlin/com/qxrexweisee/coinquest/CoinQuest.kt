package com.qxrexweisee.coinquest

import com.badlogic.gdx.ApplicationAdapter
import com.badlogic.gdx.Gdx
import com.badlogic.gdx.Input
import com.badlogic.gdx.InputAdapter
import com.badlogic.gdx.InputMultiplexer
import com.badlogic.gdx.graphics.OrthographicCamera
import com.badlogic.gdx.graphics.g2d.Sprite
import com.badlogic.gdx.graphics.g2d.SpriteBatch
import com.badlogic.gdx.math.MathUtils
import com.badlogic.gdx.math.Vector2
import com.badlogic.gdx.physics.box2d.Box2D
import com.badlogic.gdx.scenes.scene2d.Stage
import com.badlogic.gdx.scenes.scene2d.ui.Label
import com.badlogic.gdx.scenes.scene2d.ui.Skin
import com.badlogic.gdx.scenes.scene2d.ui.Table
import com.badlogic.gdx.scenes.scene2d.ui.TextButton
import com.badlogic.gdx.scenes.scene2d.ui.TextField
import com.badlogic.gdx.utils.ScreenUtils
import com.badlogic.gdx.utils.viewport.ScreenViewport
import com.qxrexweisee.coinquest.network.GameClient
import com.qxrexweisee.coinquest.network.GameServer
import com.qxrexweisee.coinquest.network.PlayerLeftPacket
import com.qxrexweisee.coinquest.network.PlayerStatePacket

class CoinQuest : ApplicationAdapter() {

    private lateinit var batch: SpriteBatch
    private lateinit var camera: OrthographicCamera
    private lateinit var assets: Assets
    private lateinit var stage: Stage
    private var level: Level? = null
    private var hud: Hud? = null

    private var server: GameServer? = null
    private var client: GameClient? = null
    private var localPeerId = -1
    private var localSpawnX = 2f
    private var localSpawnY = 3f
    private var multiplayer = false
    private var gameStarted = false

    private val remotePlayers = mutableMapOf<Int, RemotePlayer>()
    private var networkSendTimer = 0f
    private lateinit var menuStatus: Label
    private lateinit var ipInput: TextField

    private val move = Vector2()
    private var jumpRequested = false
    private var paused = false

    private var shakeTimer = 0f
    private val shakeDuration = 0.25f
    private val shakeStrength = 0.18f
    private var lastShakeX = 0f
    private var lastShakeY = 0f
    private var previousHealth = Constants.MAX_HEALTH

    private val hudObserver = object : GameObserver {
        override fun onGameUpdated(stats: RunStats, state: GameState) {
            hud?.setHealth(stats.health, Constants.MAX_HEALTH)
            hud?.setCoins(stats.coins, Constants.TOTAL_COINS)
            when (state) {
                GameState.Won -> hud?.showResult(true)
                GameState.Lost -> hud?.showResult(false)
                GameState.Playing -> Unit
            }
        }
    }

    override fun create() {
        batch = SpriteBatch()
        camera = OrthographicCamera().apply {
            setToOrtho(false, Constants.WORLD_WIDTH, Constants.WORLD_HEIGHT)
            position.set(Constants.WORLD_WIDTH / 2f, Constants.WORLD_HEIGHT / 2f, 0f)
            update()
        }
        assets = Assets().apply { load() }
        stage = Stage(ScreenViewport())
        Box2D.init()
        showMainMenu()
    }

    private fun showMainMenu(message: String = "Выберите режим игры") {
        gameStarted = false
        stage.clear()
        val root = Table().apply {
            setFillParent(true)
            center()
        }
        val title = Label("COIN QUEST", assets.skin)
        menuStatus = Label(message, assets.skin)
        ipInput = TextField("127.0.0.1", assets.skin).apply {
            messageText = "IP-адрес сервера"
        }

        val hostButton = TextButton("HOST GAME", assets.skin)
        hostButton.addListener(object : com.badlogic.gdx.scenes.scene2d.utils.ChangeListener() {
            override fun changed(event: ChangeEvent?, actor: com.badlogic.gdx.scenes.scene2d.Actor?) {
                startHost()
            }
        })
        val joinButton = TextButton("JOIN GAME", assets.skin)
        joinButton.addListener(object : com.badlogic.gdx.scenes.scene2d.utils.ChangeListener() {
            override fun changed(event: ChangeEvent?, actor: com.badlogic.gdx.scenes.scene2d.Actor?) {
                startJoin(ipInput.text.trim())
            }
        })

        root.add(title).colspan(2).padBottom(24f)
        root.row()
        root.add(hostButton).width(220f).height(48f).colspan(2).padBottom(12f)
        root.row()
        root.add(ipInput).width(220f).height(42f).colspan(2).padBottom(12f)
        root.row()
        root.add(joinButton).width(220f).height(48f).colspan(2).padBottom(16f)
        root.row()
        root.add(menuStatus).colspan(2)
        stage.addActor(root)
        Gdx.input.inputProcessor = stage
    }

    private fun startHost() {
        try {
            multiplayer = true
            menuStatus.setText("Запуск сервера...")
            server = GameServer().also { it.start() }
            startClient("127.0.0.1")
        } catch (error: Exception) {
            server?.close()
            server = null
            showMainMenu("Ошибка запуска сервера: ${error.message}")
        }
    }

    private fun startJoin(address: String) {
        if (address.isBlank()) {
            menuStatus.setText("Введите IP-адрес сервера")
            return
        }
        multiplayer = true
        startClient(address)
    }

    private fun startClient(address: String) {
        menuStatus.setText("Подключение к $address...")
        client = GameClient().also { networkClient ->
            networkClient.connect(address) { errorMessage ->
                Gdx.app.postRunnable {
                    if (!gameStarted) showMainMenu("Не удалось подключиться: $errorMessage")
                }
            }
        }
    }

    private fun startGame() {
        if (gameStarted) return
        gameStarted = true
        stage.clear()
        level = Level(assets.atlas, camera, Vector2(localSpawnX, localSpawnY))
        hud = Hud(assets.skin, stage).apply {
            onRestart = { restartLevel() }
            onPauseToggle = { paused = !paused }
        }
        level?.addObserver(hudObserver)
        previousHealth = level?.health ?: Constants.MAX_HEALTH
        Gdx.input.inputProcessor = InputMultiplexer(stage, input)
    }

    private val input = object : InputAdapter() {
        override fun keyDown(keycode: Int): Boolean {
            if (keycode == Input.Keys.ESCAPE) {
                paused = !paused
                return true
            }
            if (keycode == Input.Keys.SPACE || keycode == Input.Keys.W || keycode == Input.Keys.UP) {
                jumpRequested = true
                return true
            }
            return false
        }
    }

    override fun render() {
        val delta = Gdx.graphics.deltaTime.coerceAtMost(0.05f)
        processNetworkMessages()

        if (!gameStarted) {
            ScreenUtils.clear(0.07f, 0.09f, 0.13f, 1f)
            stage.act(delta)
            stage.draw()
            return
        }

        val currentLevel = level ?: return
        camera.position.x -= lastShakeX
        camera.position.y -= lastShakeY
        lastShakeX = 0f
        lastShakeY = 0f

        if (!paused && currentLevel.state == GameState.Playing) {
            readMovement()
            currentLevel.player.update(delta, move, jumpRequested)
            jumpRequested = false
            currentLevel.update(delta)
            if (currentLevel.health < previousHealth) shakeTimer = shakeDuration
            previousHealth = currentLevel.health
            sendLocalPosition(delta, currentLevel)
        }

        updateRemotePlayers(delta)
        updateCameraShake(delta)
        ScreenUtils.clear(0.07f, 0.09f, 0.13f, 1f)
        camera.update()
        batch.projectionMatrix = camera.combined
        batch.begin()
        currentLevel.draw(batch)
        remotePlayers.values.forEach { it.sprite.draw(batch) }
        batch.end()
        stage.act(delta)
        stage.draw()
    }

    private fun processNetworkMessages() {
        val networkClient = client ?: return
        while (true) {
            when (val packet = networkClient.poll() ?: break) {
                is GameClient.ConnectionStatus -> {
                    if (packet.message == "Disconnected" && gameStarted) {
                        paused = true
                    }
                }
                is com.qxrexweisee.coinquest.network.WelcomePacket -> {
                    localPeerId = packet.playerId
                    localSpawnX = packet.spawnX
                    localSpawnY = packet.spawnY
                    startGame()
                    println("NETWORK CLIENT: assigned player id $localPeerId")
                }
                is PlayerStatePacket -> {
                    if (packet.playerId == localPeerId) continue
                    val remote = remotePlayers.getOrPut(packet.playerId) {
                        RemotePlayer(assets.atlas.createSprite("player_idle")
                            ?: error("Нет региона player_idle"))
                    }
                    remote.setTarget(packet.x, packet.y)
                }
                is PlayerLeftPacket -> remotePlayers.remove(packet.playerId)
            }
        }
    }

    private fun sendLocalPosition(delta: Float, currentLevel: Level) {
        if (!multiplayer) return
        networkSendTimer += delta
        if (networkSendTimer < 1f / 20f) return
        networkSendTimer = 0f
        val body = currentLevel.player.body
        client?.sendMove(body.position.x, body.position.y, body.linearVelocity.x, body.linearVelocity.y)
    }

    private fun updateRemotePlayers(delta: Float) {
        remotePlayers.values.forEach { it.update(delta) }
    }

    private fun updateCameraShake(delta: Float) {
        if (shakeTimer <= 0f) return
        shakeTimer = (shakeTimer - delta).coerceAtLeast(0f)
        val intensity = shakeTimer / shakeDuration
        lastShakeX = MathUtils.random(-shakeStrength * intensity, shakeStrength * intensity)
        lastShakeY = MathUtils.random(-shakeStrength * intensity, shakeStrength * intensity)
        camera.position.x += lastShakeX
        camera.position.y += lastShakeY
    }

    private fun readMovement() {
        move.set(0f, 0f)
        if (Gdx.input.isKeyPressed(Input.Keys.A) || Gdx.input.isKeyPressed(Input.Keys.LEFT)) move.x -= 1f
        if (Gdx.input.isKeyPressed(Input.Keys.D) || Gdx.input.isKeyPressed(Input.Keys.RIGHT)) move.x += 1f
        if (move.len2() > 1f) move.nor()
    }

    private fun restartLevel() {
        level?.dispose()
        level = Level(assets.atlas, camera, Vector2(localSpawnX, localSpawnY))
        level?.addObserver(hudObserver)
        shakeTimer = 0f
        lastShakeX = 0f
        lastShakeY = 0f
        paused = false
        jumpRequested = false
    }

    override fun resize(width: Int, height: Int) {
        stage.viewport.update(width, height, true)
    }

    override fun dispose() {
        client?.close()
        server?.close()
        level?.dispose()
        stage.dispose()
        assets.dispose()
        batch.dispose()
    }

    private class RemotePlayer(val sprite: Sprite) {
        private var targetX = 2f
        private var targetY = 3f
        init { sprite.setSize(0.8f, 1.2f) }
        fun setTarget(x: Float, y: Float) {
            targetX = x
            targetY = y
        }
        fun update(delta: Float) {
            val nextX = MathUtils.lerp(sprite.x + sprite.width / 2f, targetX, (delta * 12f).coerceAtMost(1f))
            val nextY = MathUtils.lerp(sprite.y + sprite.height / 2f, targetY, (delta * 12f).coerceAtMost(1f))
            sprite.setPosition(nextX - sprite.width / 2f, nextY - sprite.height / 2f)
        }
    }
}
