package io.github.corvussoftware.corvusretro

import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.res.imageResource
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

@Composable
internal fun HomeScreen(wide: Boolean, select: () -> Unit, launch: () -> Unit, settings: () -> Unit, diagnostics: () -> Unit) {
    Column(
        Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(20.dp),
        verticalArrangement = Arrangement.spacedBy(24.dp),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Image(painterResource(R.drawable.corvusretro), null, Modifier.size(42.dp))
            Text(
                "CorvusRetro", Modifier.padding(start = 8.dp).weight(1f).semantics { heading() },
                fontWeight = FontWeight.ExtraBold, fontSize = 25.sp, letterSpacing = (-1).sp,
            )
            Text(
                "ARM64", color = MaterialTheme.colorScheme.onSurfaceVariant,
                style = MaterialTheme.typography.labelMedium, letterSpacing = 1.sp,
            )
        }
        if (BuildConfig.HAS_CGB) Surface(
            shape = MaterialTheme.shapes.extraLarge,
            color = MaterialTheme.colorScheme.primaryContainer,
        ) {
            Column(Modifier.padding(20.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                Text("CorvusCore  ·  CGB", style = MaterialTheme.typography.labelLarge)
                Text("Game Boy Color", style = MaterialTheme.typography.headlineMedium,
                    fontWeight = FontWeight.Bold)
                Text("Fichier .gbc non compressé  ·  Sans sauvegarde persistante")
                ActionButton("Ouvrir un fichier GBC", R.drawable.ic_play, select)
            }
        }
        if (wide) {
            Row(horizontalArrangement = Arrangement.spacedBy(24.dp)) {
                Box(Modifier.weight(1.25f)) { DemoCard(launch) }
                Box(Modifier.weight(1f)) { Tools(settings, diagnostics) }
            }
        } else {
            DemoCard(launch)
            Tools(settings, diagnostics)
        }
    }
}

@Composable
private fun DemoCard(launch: () -> Unit) {
    Surface(shape = MaterialTheme.shapes.extraLarge) {
        Column {
            Image(
                ImageBitmap.imageResource(R.drawable.horizon), null,
                modifier = Modifier.fillMaxWidth().aspectRatio(16f / 9),
                contentScale = ContentScale.Crop, filterQuality = FilterQuality.None,
            )
            Column(Modifier.padding(20.dp)) {
                Text(
                    "SCÈNE DE TEST", style = MaterialTheme.typography.labelMedium,
                    letterSpacing = 1.6.sp, color = MaterialTheme.colorScheme.primary,
                )
                Text(
                    "Horizon violet", Modifier.padding(top = 4.dp, bottom = 18.dp),
                    style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.Bold,
                )
                ActionButton("Lancer la session", R.drawable.ic_play, launch)
            }
        }
    }
}

@Composable
private fun Tools(settings: () -> Unit, diagnostics: () -> Unit) {
    Column {
        Text(
            "Outils", Modifier.padding(bottom = 12.dp).semantics { heading() },
            style = MaterialTheme.typography.titleLarge, fontWeight = FontWeight.SemiBold,
        )
        Surface(shape = MaterialTheme.shapes.extraLarge) {
            Column {
                ToolRow("Diagnostic", "JNI, Vulkan et audio", R.drawable.ic_pulse, diagnostics)
                HorizontalDivider(Modifier.padding(horizontal = 18.dp))
                ToolRow("Paramètres", "Thème de l’application", R.drawable.ic_sliders, settings)
            }
        }
        Text(
            "CorvusRetro ${BuildConfig.VERSION_NAME}", Modifier.padding(top = 20.dp),
            color = MaterialTheme.colorScheme.onSurfaceVariant, style = MaterialTheme.typography.bodySmall,
        )
    }
}

@Composable
private fun ToolRow(name: String, description: String, icon: Int, onClick: () -> Unit) {
    Surface(onClick = onClick) {
        Row(Modifier.fillMaxWidth().padding(16.dp), verticalAlignment = Alignment.CenterVertically) {
            Surface(shape = MaterialTheme.shapes.medium, color = MaterialTheme.colorScheme.surfaceVariant) {
                Icon(painterResource(icon), null, Modifier.padding(10.dp), tint = MaterialTheme.colorScheme.primary)
            }
            Column(Modifier.weight(1f).padding(horizontal = 14.dp)) {
                Text(name, style = MaterialTheme.typography.titleMedium)
                Text(description, color = MaterialTheme.colorScheme.onSurfaceVariant,
                    style = MaterialTheme.typography.bodySmall)
            }
            Icon(painterResource(R.drawable.ic_next), null, Modifier.size(18.dp))
        }
    }
}
