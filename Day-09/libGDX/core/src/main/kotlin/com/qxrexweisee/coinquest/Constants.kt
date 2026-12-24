package com.qxrexweisee.coinquest

object Constants {
    const val WORLD_WIDTH = 20f
    const val WORLD_HEIGHT = 11.25f
    const val PPM = 64f                 // 64 пикселя = 1 метр

    const val TIME_STEP = 1f / 60f
    const val VELOCITY_ITERATIONS = 6
    const val POSITION_ITERATIONS = 2

    const val PLAYER_SPEED = 5f          // м/с
    const val JUMP_IMPULSE = 6.5f         // кг·м/с
    const val MAX_HEALTH = 3
    const val TOTAL_COINS = 5
    const val LEVEL_WIDTH = 40f          // метров, шире камеры
}
