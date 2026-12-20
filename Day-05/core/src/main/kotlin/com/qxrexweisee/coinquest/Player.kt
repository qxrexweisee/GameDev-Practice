package com.qxrexweisee.coinquest

import com.badlogic.gdx.graphics.g2d.Sprite
import com.badlogic.gdx.graphics.g2d.SpriteBatch
import com.badlogic.gdx.graphics.g2d.TextureAtlas
import com.badlogic.gdx.math.Vector2
import com.badlogic.gdx.physics.box2d.Body
import com.badlogic.gdx.physics.box2d.BodyDef
import com.badlogic.gdx.physics.box2d.PolygonShape
import com.badlogic.gdx.physics.box2d.World

class Player(world: World, atlas: TextureAtlas, start: Vector2) {
    val body: Body
    private val sprite: Sprite =
        atlas.createSprite("player_idle") ?: error("Нет региона player_idle")

    var grounded = false
    private var invulnerable = 0f

    init {
        val def = BodyDef().apply {
            type = BodyDef.BodyType.DynamicBody
            position.set(start)
            fixedRotation = true
        }
        body = world.createBody(def)
        val shape = PolygonShape().apply { setAsBox(0.4f, 0.6f) }
        body.createFixture(shape, 1f).apply {
            friction = 0.2f
            restitution = 0f
        }
        shape.dispose()
        body.userData = this
        sprite.setSize(0.8f, 1.2f)
        sprite.setOriginCenter()
    }

    fun update(delta: Float, move: Vector2, jump: Boolean) {
        invulnerable = (invulnerable - delta).coerceAtLeast(0f)
        body.setLinearVelocity(move.x * Constants.PLAYER_SPEED, body.linearVelocity.y)
        if (jump) jump()
    }

    fun jump() {
        if (!grounded) return
        body.applyLinearImpulse(
            0f, Constants.JUMP_IMPULSE,
            body.worldCenter.x, body.worldCenter.y, true
        )
        grounded = false
    }

    fun hit(): Boolean {
        if (invulnerable > 0f) return false
        invulnerable = 1f
        return true
    }

    fun syncSprite() {
        sprite.setPosition(body.position.x - sprite.width / 2f, body.position.y - sprite.height / 2f)
    }

    fun draw(batch: SpriteBatch) = sprite.draw(batch)

    fun reset(position: Vector2) {
        body.setTransform(position, 0f)
        body.setLinearVelocity(Vector2.Zero)
        invulnerable = 0f
    }
}
