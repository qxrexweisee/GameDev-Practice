
package com.qxrexweisee.coinquest

import com.badlogic.gdx.assets.AssetManager
import com.badlogic.gdx.graphics.g2d.TextureAtlas
import com.badlogic.gdx.scenes.scene2d.ui.Skin
import com.badlogic.gdx.utils.Disposable

class Assets : Disposable {

    private val manager = AssetManager()

    fun load() {
        manager.load("images/game.atlas", TextureAtlas::class.java)
        manager.load("ui/uiskin.json", Skin::class.java)
        manager.finishLoading()
    }

    val atlas: TextureAtlas
        get() = manager.get("images/game.atlas", TextureAtlas::class.java)

    val skin: Skin
        get() = manager.get("ui/uiskin.json", Skin::class.java)

    override fun dispose() {
        manager.dispose()
    }
}
