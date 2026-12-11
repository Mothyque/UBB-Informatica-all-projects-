package com.example.euroleagueapp.services

import android.content.Context
import androidx.work.CoroutineWorker
import androidx.work.WorkerParameters
import com.example.euroleagueapp.data.AppDatabase
import com.example.euroleagueapp.data.PlayerEntity
import com.example.euroleagueapp.data.TokenManager
import com.example.euroleagueapp.model.PlayerRequest
import com.example.euroleagueapp.network.RetrofitClient
import kotlinx.coroutines.flow.first

class SyncWorker(
    appContext: Context,
    workerParams: WorkerParameters
) : CoroutineWorker(appContext, workerParams) {

    override suspend fun doWork(): Result {
        val tokenManager = TokenManager(applicationContext)
        val token = tokenManager.tokenFlow.first() ?: return Result.failure()
        RetrofitClient.authToken = token

        val dao = AppDatabase.getDatabase(applicationContext).playerDao()
        val pendingPlayers = dao.getPendingSyncPlayers()

        if (pendingPlayers.isEmpty()) {
            return Result.success()
        }

        return try {
            for (entity in pendingPlayers) {
                val request = PlayerRequest(
                    name = entity.name,
                    team = entity.team,
                    pointsPerGame = entity.pointsPerGame,
                    birthDate = entity.birthDate,
                    isCaptain = entity.isCaptain,
                    photo = entity.photo
                )

                if (entity.id.startsWith("local_")) {
                    val created = RetrofitClient.apiService.createPlayer(request)
                    dao.deleteById(entity.id)
                    dao.insertPlayer(PlayerEntity.fromDomainModel(created, isPendingSync = false))
                } else {
                    val updated = RetrofitClient.apiService.updatePlayer(entity.id, request)
                    dao.insertPlayer(PlayerEntity.fromDomainModel(updated, isPendingSync = false))
                }
            }

            NotificationHelper.showPlayerNotification(
                applicationContext,
                "Sincronizare completă",
                "${pendingPlayers.size} jucător(i) salvați offline au fost sincronizați cu serverul."
            )

            Result.success()
        } catch (e: Exception) {
            Result.retry()
        }
    }
}