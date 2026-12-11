package com.example.euroleagueapp.network

import com.example.euroleagueapp.model.LoginRequest
import com.example.euroleagueapp.model.LoginResponse
import com.example.euroleagueapp.model.Player
import com.example.euroleagueapp.model.PlayerRequest
import retrofit2.http.*

interface EuroleagueApiService {

    @POST("api/auth/login")
    suspend fun login(@Body request: LoginRequest): LoginResponse

    @GET("api/players")
    suspend fun getPlayers(): List<Player>

    @GET("api/players/{id}")
    suspend fun getPlayerById(@Path("id") id: String): Player

    @POST("api/players")
    suspend fun createPlayer(@Body player: PlayerRequest): Player

    @PUT("api/players/{id}")
    suspend fun updatePlayer(@Path("id") id: String, @Body player: PlayerRequest): Player

    @DELETE("api/players/{id}")
    suspend fun deletePlayer(@Path("id") id: String)
}