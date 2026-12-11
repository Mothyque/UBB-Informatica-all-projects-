package com.example.euroleagueapp

import android.Manifest
import android.os.Build
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.lifecycle.viewmodel.compose.viewModel
import androidx.navigation.NavType
import androidx.navigation.compose.NavHost
import androidx.navigation.compose.composable
import androidx.navigation.compose.rememberNavController
import androidx.navigation.navArgument
import com.example.euroleagueapp.ui.screens.LoginScreen
import com.example.euroleagueapp.ui.screens.PlayerDetailScreen
import com.example.euroleagueapp.ui.screens.PlayerListScreen
import com.example.euroleagueapp.ui.theme.EuroleagueAppTheme
import com.example.euroleagueapp.viewmodel.EuroleagueViewModel

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            EuroleagueAppTheme {
                Surface(color = MaterialTheme.colorScheme.background) {
                    EuroleagueAppNavigation()
                }
            }
        }
    }
}

@Composable
fun EuroleagueAppNavigation() {
    val navController = rememberNavController()
    val viewModel: EuroleagueViewModel = viewModel()

    val notificationPermissionLauncher = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.RequestPermission(),
        onResult = { }
    )

    LaunchedEffect(Unit) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            notificationPermissionLauncher.launch(Manifest.permission.POST_NOTIFICATIONS)
        }
    }

    if (viewModel.isInitializing) {
        Box(modifier = Modifier.fillMaxSize(), contentAlignment = Alignment.Center) {
            CircularProgressIndicator()
        }
        return
    }

    NavHost(
        navController = navController,
        startDestination = if (viewModel.isLoggedIn) "players" else "login"
    ) {
        composable("login") {
            LoginScreen(
                viewModel = viewModel,
                onLoginSuccess = {
                    navController.navigate("players") {
                        popUpTo("login") { inclusive = true }
                    }
                }
            )
        }

        composable("players") {
            PlayerListScreen(
                viewModel = viewModel,
                onPlayerClick = { playerId ->
                    navController.navigate("player/$playerId")
                },
                onAddClick = {
                    navController.navigate("player/new")
                },
                onLogout = {
                    navController.navigate("login") {
                        popUpTo("players") { inclusive = true }
                    }
                }
            )
        }

        composable(
            route = "player/{playerId}",
            arguments = listOf(navArgument("playerId") { type = NavType.StringType })
        ) { backStackEntry ->
            val playerId = backStackEntry.arguments?.getString("playerId")
            PlayerDetailScreen(
                playerId = playerId,
                viewModel = viewModel,
                onNavigateBack = { navController.popBackStack() }
            )
        }
    }
}