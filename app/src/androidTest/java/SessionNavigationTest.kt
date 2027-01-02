package io.github.corvussoftware.corvusretro

import androidx.compose.ui.test.assertHasClickAction
import androidx.compose.ui.test.assertIsDisplayed
import androidx.compose.ui.test.junit4.createAndroidComposeRule
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithContentDescription
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.lifecycle.Lifecycle
import org.junit.Rule
import org.junit.Test

class SessionNavigationTest {
    @get:Rule val app = createAndroidComposeRule<MainActivity>()

    private fun awaitLabel(label: String) {
        app.waitUntil(timeoutMillis = 5_000) {
            app.onAllNodesWithText(label).fetchSemanticsNodes().isNotEmpty()
        }
        app.onNodeWithText(label).performScrollTo().assertIsDisplayed()
    }

    private fun click(label: String) {
        app.onNodeWithText(label).performScrollTo().assertHasClickAction().performClick()
    }

    @Test
    fun manualPauseSurvivesRecreationAndBackground() {
        click("Lancer la session")
        awaitLabel("Session active")
        awaitLabel("Cœur de test · Trame 1")
        click("Pause")
        awaitLabel("En pause")
        val scenario = app.activityRule.scenario
        scenario.recreate()
        awaitLabel("En pause")
        scenario.moveToState(Lifecycle.State.CREATED)
        scenario.moveToState(Lifecycle.State.RESUMED)
        awaitLabel("En pause")
        awaitLabel("Cœur de test · Trame 1")
        click("Reprendre")
        awaitLabel("Session active")
        awaitLabel("Cœur de test · Trame 2")
        click("Terminer")
        awaitLabel("Lancer la session")
    }

    @Test
    fun settingsOfferAllThemesAndAnAccessibleReturn() {
        click("Paramètres")
        for (theme in listOf("Système", "Clair", "Sombre")) {
            app.onNodeWithText(theme).performScrollTo().assertHasClickAction()
        }
        app.onNodeWithContentDescription("Retour à l’accueil").performScrollTo().performClick()
        awaitLabel("Lancer la session")
    }
}
