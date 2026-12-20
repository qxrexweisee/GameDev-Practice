package com.qxrexweisee.coinquest.lwjgl3

import com.badlogic.gdx.backends.lwjgl3.Lwjgl3Application
import com.badlogic.gdx.backends.lwjgl3.Lwjgl3ApplicationConfiguration
import com.qxrexweisee.coinquest.CoinQuest

fun main() {
    val config = Lwjgl3ApplicationConfiguration().apply {
        setTitle("CoinQuest")
        setWindowedMode(1280, 720)
        useVsync(true)
        setForegroundFPS(60)
        setResizable(true)
    }
    Lwjgl3Application(CoinQuest(), config)
}
