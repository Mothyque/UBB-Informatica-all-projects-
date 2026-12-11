package com.example.euroleagueapp.model

data class Player(
    val id: String = "",
    val name: String = "",
    val team: String = "",
    val pointsPerGame: Double = 0.0,
    val birthDate: String = "",
    val isCaptain: Boolean = false,
    val userId: String? = null,
    val photo: String? = null
)

data class PlayerRequest(
    val name: String,
    val team: String,
    val pointsPerGame: Double,
    val birthDate: String,
    val isCaptain: Boolean,
    val photo: String? = null
)

data class LoginRequest(
    val username: String,
    val password: String
)

data class LoginResponse(
    val token: String,
    val user: UserDto? = null
)

data class UserDto(
    val id: String,
    val username: String
)