
package com.qxrexweisee.coinquest

import com.badlogic.gdx.graphics.g2d.Sprite
import com.badlogic.gdx.graphics.g2d.SpriteBatch
import com.badlogic.gdx.graphics.g2d.TextureAtlas
import com.badlogic.gdx.math.Vector2
import com.badlogic.gdx.physics.box2d.Body
import com.badlogic.gdx.physics.box2d.BodyDef
import com.badlogic.gdx.physics.box2d.PolygonShape
import com.badlogic.gdx.physics.box2d.World

class Enemy(
    world: World,
    atlas: TextureAtlas,
    x: Float,
    y: Float
) {
    val body: Body

    private val sprite: Sprite =
        atlas.createSprite("enemy")
            ?: error("Нет региона enemy")

    private var direction = -1f

    private val forward = Vector2()
    private val toPlayer = Vector2()

    private val detectionRadius = 7f

    var isPlayerDetected = false
        private set

    var playerSide = 0
        private set

    init {
        val def = BodyDef().apply {
            type = BodyDef.BodyType.DynamicBody
            position.set(x, y)
            fixedRotation = true
        }

        body = world.createBody(def)

        val shape = PolygonShape().apply {
            setAsBox(0.4f, 0.6f)
        }

        body.createFixture(shape, 1f).friction = 0.2f

        shape.dispose()

        body.userData = this

        sprite.setSize(0.8f, 1.2f)
        sprite.setOriginCenter()

        updateSpriteDirection()
    }

    fun update(playerPosition: Vector2) {
        val enemyPosition = body.position

        // Направление от врага к игроку.
        toPlayer.set(
            playerPosition.x - enemyPosition.x,
            playerPosition.y - enemyPosition.y
        )

        val distance = toPlayer.len()

        // Нормализация вектора.
        if (distance > 0.0001f) {
            toPlayer.nor()
        }

        // Направление взгляда врага.
        forward.set(direction, 0f)

        // DOT PRODUCT: проверка направления игрока.
        val dot = forward.dot(toPlayer)

        // CROSS PRODUCT: определение стороны относительно направления.
        val cross = forward.crs(toPlayer)

        playerSide = when {
            cross > 0.001f -> 1
            cross < -0.001f -> -1
            else -> 0
        }

        // Обнаружение игрока.
        isPlayerDetected =
            distance <= detectionRadius && dot > -0.25f

        if (isPlayerDetected) {
            println(
                "PLAYER DETECTED! Dot: $dot | " +
                    "Cross: $cross | Side: $playerSide"
            )
        }

        // Реакция на обнаружение.
        if (isPlayerDetected && kotlin.math.abs(toPlayer.x) > 0.001f) {
            direction = if (playerSide == 0) {
                if (toPlayer.x > 0f) 1f else -1f
            } else {
                if (toPlayer.x > 0f) 1f else -1f
            }

            updateSpriteDirection()
        }

        // Патрулирование.
        if (!isPlayerDetected) {
            if (enemyPosition.x < 14f) {
                direction = 1f
            }

            if (enemyPosition.x > 18f) {
                direction = -1f
            }

            updateSpriteDirection()
        }

        body.setLinearVelocity(
            direction * 1.5f,
            body.linearVelocity.y
        )
    }

    private fun updateSpriteDirection() {
        sprite.setFlip(direction < 0f, false)
    }

    fun syncSprite() {
        sprite.setPosition(
            body.position.x - sprite.width / 2f,
            body.position.y - sprite.height / 2f
        )
    }

    fun draw(batch: SpriteBatch) {
        sprite.draw(batch)
    }
}
