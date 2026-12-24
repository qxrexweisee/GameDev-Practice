package com.qxrexweisee.coinquest

interface GameObserver {
    fun onGameUpdated(stats: RunStats, state: GameState)
}
