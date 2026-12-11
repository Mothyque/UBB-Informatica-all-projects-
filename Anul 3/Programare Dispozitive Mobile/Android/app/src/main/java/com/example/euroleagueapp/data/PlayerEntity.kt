package com.example.euroleagueapp.data

import androidx.room.Entity
import androidx.room.PrimaryKey
import com.example.euroleagueapp.model.Player

@Entity(tableName = "players")
data class PlayerEntity(
    @PrimaryKey val id: String,
    val name: String,
    val team: String,
    val pointsPerGame: Double,
    val birthDate: String,
    val isCaptain: Boolean,
    val userId: String? = null,
    val photo: String? = null,
    val isPendingSync: Boolean = false // marchează modificările făcute offline
) {
    fun toDomainModel() = Player(
        id = id,
        name = name,
        team = team,
        pointsPerGame = pointsPerGame,
        birthDate = birthDate,
        isCaptain = isCaptain,
        userId = userId,
        photo = photo
    )

    companion object {
        fun fromDomainModel(player: Player, isPendingSync: Boolean = false) = PlayerEntity(
            id = player.id,
            name = player.name,
            team = player.team,
            pointsPerGame = player.pointsPerGame,
            birthDate = player.birthDate,
            isCaptain = player.isCaptain,
            userId = player.userId,
            photo = player.photo,
            isPendingSync = isPendingSync
        )
    }
}