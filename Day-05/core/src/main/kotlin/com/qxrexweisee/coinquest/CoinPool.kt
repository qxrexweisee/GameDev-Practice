package com.qxrexweisee.coinquest

import com.badlogic.gdx.graphics.g2d.Sprite
import com.badlogic.gdx.graphics.g2d.TextureAtlas
import com.badlogic.gdx.math.Vector2
import com.badlogic.gdx.physics.box2d.Body
import com.badlogic.gdx.physics.box2d.BodyDef
import com.badlogic.gdx.physics.box2d.CircleShape
import com.badlogic.gdx.physics.box2d.World

class CoinPool(
    private val world: World,
    atlas: TextureAtlas,
    positions: List<Vector2>
) {

    class Coin(
        val body: Body,
        val sprite: Sprite,
        val spawnPosition: Vector2
    ) {
        var available = true
        var respawnTimer = 0f
    }

    private val coins = mutableListOf<Coin>()

    private val respawnDelay = 3f

    init {
        for (position in positions) {
            val bodyDef = BodyDef().apply {
                type = BodyDef.BodyType.StaticBody
                this.position.set(position)
            }

            val body = world.createBody(bodyDef)

            val shape = CircleShape().apply {
                radius = 0.35f
            }

            body.createFixture(shape, 0f).isSensor = true
            shape.dispose()

            val sprite = atlas.createSprite("coin")
                ?: error("Нет региона coin")

            sprite.setSize(0.5f, 0.5f)

            val coin = Coin(
                body = body,
                sprite = sprite,
                spawnPosition = Vector2(position)
            )

            body.userData = coin

            coins.add(coin)
        }

        println("COIN POOL CREATED: ${coins.size} coins")
    }

    fun collect(coin: Coin) {
        if (!coin.available) return

        coin.available = false
        coin.respawnTimer = respawnDelay

        // Отключаем тело, но не уничтожаем его.
        coin.body.setActive(false)

        println("COIN COLLECTED: returned to pool")
    }

    fun update(delta: Float) {
        for (coin in coins) {
            if (coin.available) continue

            coin.respawnTimer -= delta

            if (coin.respawnTimer <= 0f) {
                // Возвращаем тот же объект на исходную позицию.
                coin.body.setTransform(
                    coin.spawnPosition,
                    0f
                )

                coin.body.setActive(true)
                coin.available = true

                println("COIN RESPAWNED: reused from pool")
            }
        }
    }

    fun getActiveCoins(): List<Coin> {
        return coins.filter { it.available }
    }

    fun getPoolSize(): Int {
        return coins.size
    }

    fun dispose() {
        // Тела уничтожает World при его dispose().
        coins.clear()
    }
}
