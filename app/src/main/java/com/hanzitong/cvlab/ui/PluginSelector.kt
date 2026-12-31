package com.hanzitong.cvlab.ui

import androidx.compose.material3.ScrollableTabRow
import androidx.compose.material3.Tab
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import com.hanzitong.cvlab.viewmodel.PluginInfo

@Composable
fun PluginSelector(
    plugins: List<PluginInfo>,
    selected: String,
    onSelect: (String) -> Unit,
    modifier: Modifier = Modifier
) {
    if (plugins.isEmpty()) return
    val selectedIndex = plugins.indexOfFirst { it.name == selected }.coerceAtLeast(0)
    // ScrollableTabRow は、各タブを名前の幅で並べ、画面に収まらない分を横にスクロールさせる。
    // TabRow はタブを画面の幅に均等に詰めるので、長い名前が折り返される（issue #8）
    ScrollableTabRow(
        selectedTabIndex = selectedIndex,
        modifier         = modifier,
        edgePadding      = 8.dp
    ) {
        plugins.forEach { plugin ->
            Tab(
                selected = selected == plugin.name,
                onClick  = { onSelect(plugin.name) },
                text     = { Text(plugin.name, maxLines = 1, overflow = TextOverflow.Clip) },
                modifier = Modifier.semantics {
                    contentDescription = "${plugin.name} plugin"
                }
            )
        }
    }
}
