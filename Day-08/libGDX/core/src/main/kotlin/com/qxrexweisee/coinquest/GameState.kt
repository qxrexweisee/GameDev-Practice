package com.qxrexweisee.coinquest

sealed interface GameState {
    data object Playing : GameState
    data object Won : GameState
    data object Lost : GameState
}

data class RunStats(val coins: Int, val health: Int)
