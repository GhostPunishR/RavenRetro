package io.github.corvussoftware.corvusretro

import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.unit.dp

@Composable
internal fun SettingsScreen(selected: Appearance, onSelect: (Appearance) -> Unit, onBack: () -> Unit) {
    Box(Modifier.fillMaxSize(), contentAlignment = Alignment.TopCenter) {
        Column(
            Modifier.widthIn(max = 600.dp).fillMaxWidth()
                .verticalScroll(rememberScrollState()).padding(20.dp),
        ) {
            PageTitle("Paramètres", onBack)
            Text("Thème", Modifier.padding(vertical = 20.dp), style = MaterialTheme.typography.titleLarge)
            Surface(shape = MaterialTheme.shapes.extraLarge) {
                Column(Modifier.selectableGroup()) {
                    Appearance.entries.forEach { option ->
                        val checked = option == selected
                        Row(
                            Modifier.fillMaxWidth().selectable(checked, role = Role.RadioButton) {
                                onSelect(option)
                            }.padding(horizontal = 20.dp, vertical = 18.dp),
                            verticalAlignment = Alignment.CenterVertically,
                        ) {
                            Text(option.title, Modifier.weight(1f), style = MaterialTheme.typography.titleMedium)
                            RadioButton(selected = checked, onClick = null)
                        }
                    }
                }
            }
            Text(
                "Le mode Système suit le thème de votre appareil.",
                Modifier.padding(top = 16.dp), color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
    }
}
