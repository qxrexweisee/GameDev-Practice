package com.qxrexweisee.coinquest

import com.badlogic.gdx.graphics.g2d.Sprite
import com.badlogic.gdx.graphics.g2d.SpriteBatch
import com.badlogic.gdx.graphics.g2d.TextureAtlas
import com.badlogic.gdx.physics.box2d.Body
import com.badlogic.gdx.physics.box2d.BodyDef
import com.badlogic.gdx.physics.box2d.PolygonShape
import com.badlogic.gdx.physics.box2d.World

class Enemy(world: World, atlas: TextureAtlas, x: Float, y: Float) {
    val body: Body
    private val sprite: Sprite =
        atlas.createSprite("enemy") ?: error("Нет региона enemy")
    private var direction = -1f

    init {
        val def = BodyDef().apply {
            type = BodyDef.BodyType.DynamicBody
            position.set(x, y)
            fixedRotation = true
        }
        body = world.createBody(def)
        val shape = PolygonShape().apply { setAsBox(0.4f, 0.6f) }
        body.createFixture(shape, 1f).friction = 0.2f
        shape.dispose()
        body.userData = this
        sprite.setSize(0.8f, 1.2f)
        sprite.setOriginCenter()
    }

    fun update() {
        if (body.position.x < 14f) direction = 1f
        if (body.position.x > 18f) direction = -1f
        body.setLinearVelocity(direction * 1.5f, body.linearVelocity.y)
    }

    fun syncSprite() {
        sprite.setPosition(body.position.x - sprite.width / 2f, body.position.y - sprite.height / 2f)
    }

    fun draw(batch: SpriteBatch) = sprite.draw(batch)
}
