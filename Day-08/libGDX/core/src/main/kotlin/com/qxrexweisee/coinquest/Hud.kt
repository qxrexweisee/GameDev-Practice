package com.qxrexweisee.coinquest

import com.badlogic.gdx.scenes.scene2d.Actor
import com.badlogic.gdx.scenes.scene2d.Stage
import com.badlogic.gdx.scenes.scene2d.ui.*
import com.badlogic.gdx.scenes.scene2d.utils.ChangeListener

class Hud(private val skin: Skin, private val stage: Stage) : Table() {
    private val health = ProgressBar(0f, 1f, 0.01f, false, skin)
    private val coins = Label("Монеты: 0 / 5", skin)
    private val overlay = Table().apply { isVisible = false }

    var onRestart: () -> Unit = {}
    var onPauseToggle: () -> Unit = {}

    init {
        setFillParent(true)
        top().pad(16f)
        add(health).width(220f).height(18f).left()
        add(coins).expandX().right()
        row()
        val pause = TextButton("Пауза", skin)
        pause.addListener(object : ChangeListener() {
            override fun changed(event: ChangeEvent?, actor: Actor?) = onPauseToggle()
        })
        add(pause).colspan(2).right().padTop(8f)
        stage.addActor(this)
        stage.addActor(overlay)
    }

    fun setHealth(current: Int, max: Int) {
        health.value = current.toFloat() / max
    }

    fun setCoins(current: Int, total: Int) {
        coins.setText("Монеты: $current / $total")
    }


    fun showResult(won: Boolean) {
        overlay.clear()
        overlay.setFillParent(true)
        overlay.center()

        val resultLabel = Label(
            if (won) "YOU WIN!" else "GAME OVER",
            skin
        )

        overlay.add(resultLabel)
            .width(300f)
            .height(70f)
            .center()

        overlay.row()

        val again = TextButton("RESTART", skin)

        again.addListener(object : ChangeListener() {
            override fun changed(event: ChangeEvent?, actor: Actor?) {
                overlay.isVisible = false
                onRestart()
            }
        })

        overlay.add(again)
            .width(200f)
            .height(55f)
            .padTop(20f)

        overlay.isVisible = true
    }

}
