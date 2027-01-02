package io.github.corvussoftware.corvusretro

import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp

private val Night = darkColorScheme(
    primary = Color(0xFFC0A6FF), onPrimary = Color(0xFF21133B),
    background = Color(0xFF100F19), onBackground = Color(0xFFF9F6FF),
    surface = Color(0xFF1E1C2C), onSurface = Color(0xFFF9F6FF),
    surfaceVariant = Color(0xFF322D47), onSurfaceVariant = Color(0xFFC1BCD3),
    outlineVariant = Color(0xFF393449),
)
private val Day = lightColorScheme(
    primary = Color(0xFF6540B8), onPrimary = Color.White,
    background = Color(0xFFF4F2FB), onBackground = Color(0xFF211C32),
    surface = Color.White, onSurface = Color(0xFF211C32),
    surfaceVariant = Color(0xFFEEE8FF), onSurfaceVariant = Color(0xFF60576F),
    outlineVariant = Color(0xFFE7E1F1),
)

@Composable
internal fun CorvusRetroTheme(dark: Boolean, content: @Composable () -> Unit) {
    MaterialTheme(colorScheme = if (dark) Night else Day, content = content)
}

@Composable
internal fun PageTitle(title: String, onBack: () -> Unit) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        IconButton(onClick = onBack) {
            Icon(painterResource(R.drawable.ic_back), "Retour à l’accueil")
        }
        Text(
            title, style = MaterialTheme.typography.headlineSmall, fontWeight = FontWeight.Bold,
            modifier = Modifier.padding(start = 8.dp).semantics { heading() },
        )
    }
}

@Composable
internal fun ActionButton(title: String, icon: Int, onClick: () -> Unit, enabled: Boolean = true) {
    Button(
        onClick = onClick, enabled = enabled,
        modifier = Modifier.fillMaxWidth().heightIn(min = 54.dp),
        shape = MaterialTheme.shapes.large,
    ) {
        Icon(painterResource(icon), null, Modifier.size(20.dp))
        Spacer(Modifier.width(10.dp))
        Text(title, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold)
    }
}
