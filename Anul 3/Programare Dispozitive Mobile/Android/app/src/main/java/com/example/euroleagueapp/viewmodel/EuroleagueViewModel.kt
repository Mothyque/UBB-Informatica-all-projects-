package com.example.euroleagueapp.viewmodel

import android.app.Application
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import androidx.work.*
import com.example.euroleagueapp.data.AppDatabase
import com.example.euroleagueapp.data.PlayerEntity
import com.example.euroleagueapp.data.TokenManager
import com.example.euroleagueapp.model.LoginRequest
import com.example.euroleagueapp.model.Player
import com.example.euroleagueapp.model.PlayerRequest
import com.example.euroleagueapp.network.RetrofitClient
import com.example.euroleagueapp.services.NetworkObserver
import com.example.euroleagueapp.services.NotificationHelper
import com.example.euroleagueapp.services.SyncWorker
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.launch
import java.util.UUID
import java.util.concurrent.TimeUnit

class EuroleagueViewModel(application: Application) : AndroidViewModel(application) {

    private val tokenManager = TokenManager(application)
    private val playerDao = AppDatabase.getDatabase(application).playerDao()
    private val networkObserver = NetworkObserver(application)
    private val workManager = WorkManager.getInstance(application)

    var isLoggedIn by mutableStateOf(false)
        private set

    var isInitializing by mutableStateOf(true)
        private set

    var isLoading by mutableStateOf(false)
        private set

    var isOnline by mutableStateOf(true)
        private set

    var errorMessage by mutableStateOf<String?>(null)
        private set

    var players by mutableStateOf<List<Player>>(emptyList())
        private set

    init {
        NotificationHelper.createNotificationChannel(application)

        viewModelScope.launch {
            networkObserver.isOnlineFlow.collect { online ->
                isOnline = online
                if (online && isLoggedIn) {
                    scheduleBackgroundSync()
                }
            }
        }

        viewModelScope.launch {
            playerDao.getAllPlayersFlow().collect { entities ->
                players = entities.map { it.toDomainModel() }
            }
        }

        viewModelScope.launch {
            val savedToken = tokenManager.tokenFlow.first()
            if (!savedToken.isNullOrBlank()) {
                RetrofitClient.authToken = savedToken
                isLoggedIn = true
                fetchPlayers()
            }
            isInitializing = false
        }
    }

    fun clearError() {
        errorMessage = null
    }

    fun login(username: String, password: String, onSuccess: () -> Unit) {
        if (username.isBlank() || password.isBlank()) {
            errorMessage = "Completează username-ul și parola."
            return
        }

        viewModelScope.launch {
            isLoading = true
            errorMessage = null
            try {
                val response = RetrofitClient.apiService.login(LoginRequest(username, password))
                RetrofitClient.authToken = response.token
                tokenManager.saveToken(response.token)
                isLoggedIn = true
                fetchPlayers()
                onSuccess()
            } catch (e: Exception) {
                errorMessage = "Eroare: ${e.localizedMessage ?: "autentificare eșuată"}"
            } finally {
                isLoading = false
            }
        }
    }

    fun logout(onLoggedOut: () -> Unit) {
        viewModelScope.launch {
            tokenManager.clearToken()
            playerDao.clearAll()
            RetrofitClient.authToken = null
            isLoggedIn = false
            onLoggedOut()
        }
    }

    fun fetchPlayers() {
        viewModelScope.launch {
            isLoading = true
            errorMessage = null
            try {
                val remotePlayers = RetrofitClient.apiService.getPlayers()
                playerDao.clearSyncedPlayers()
                playerDao.insertAll(remotePlayers.map { PlayerEntity.fromDomainModel(it, isPendingSync = false) })
            } catch (e: Exception) {
                if (isOnline) {
                    errorMessage = "Nu s-au putut actualiza datele de pe server."
                }
            } finally {
                isLoading = false
            }
        }
    }

    fun savePlayer(request: PlayerRequest, id: String? = null, onSuccess: () -> Unit) {
        viewModelScope.launch {
            isLoading = true
            errorMessage = null
            val context = getApplication<Application>()
            try {
                if (id == null) {
                    val created = RetrofitClient.apiService.createPlayer(request)
                    playerDao.insertPlayer(PlayerEntity.fromDomainModel(created, isPendingSync = false))
                    NotificationHelper.showPlayerNotification(
                        context,
                        "Jucător adăugat",
                        "${request.name} (${request.team}) a fost salvat cu succes."
                    )
                } else {
                    val updated = RetrofitClient.apiService.updatePlayer(id, request)
                    playerDao.insertPlayer(PlayerEntity.fromDomainModel(updated, isPendingSync = false))
                    NotificationHelper.showPlayerNotification(
                        context,
                        "Jucător actualizat",
                        "Datele pentru ${request.name} au fost actualizate."
                    )
                }
                scheduleBackgroundSync()
                onSuccess()
            } catch (e: Exception) {
                val offlineId = id ?: "local_${UUID.randomUUID()}"
                val offlineEntity = PlayerEntity(
                    id = offlineId,
                    name = request.name,
                    team = request.team,
                    pointsPerGame = request.pointsPerGame,
                    birthDate = request.birthDate,
                    isCaptain = request.isCaptain,
                    photo = request.photo,
                    isPendingSync = true
                )
                playerDao.insertPlayer(offlineEntity)
                NotificationHelper.showPlayerNotification(
                    context,
                    "Salvat offline",
                    "${request.name} a fost salvat local și va fi sincronizat prin WorkManager."
                )
                scheduleBackgroundSync()
                onSuccess()
            } finally {
                isLoading = false
            }
        }
    }

    fun deletePlayer(id: String, onSuccess: () -> Unit) {
        viewModelScope.launch {
            isLoading = true
            errorMessage = null
            try {
                if (!id.startsWith("local_")) {
                    RetrofitClient.apiService.deletePlayer(id)
                }
                playerDao.deleteById(id)
                onSuccess()
            } catch (e: Exception) {
                errorMessage = "Ștergerea necesită conexiune la internet."
            } finally {
                isLoading = false
            }
        }
    }

    private fun scheduleBackgroundSync() {
        val constraints = Constraints.Builder()
            .setRequiredNetworkType(NetworkType.CONNECTED)
            .build()

        val syncRequest = OneTimeWorkRequestBuilder<SyncWorker>()
            .setConstraints(constraints)
            .setBackoffCriteria(
                BackoffPolicy.LINEAR,
                10,
                TimeUnit.SECONDS
            )
            .build()

        workManager.enqueueUniqueWork(
            "euroleague_sync_work",
            ExistingWorkPolicy.REPLACE,
            syncRequest
        )

    }
}