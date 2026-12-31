package com.hanzitong.cvlab.ui

import androidx.compose.foundation.layout.*
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.hanzitong.cvlab.viewmodel.MainViewModel

@Composable
fun MainScreen(viewModel: MainViewModel) {
    val state by viewModel.uiState.collectAsStateWithLifecycle()
    val selectedPluginDefs = state.plugins.find { it.name == state.selectedPlugin }?.params ?: emptyList()

    Column(
        modifier = Modifier
            .fillMaxSize()
            .windowInsetsPadding(WindowInsets.systemBars)
    ) {
        PluginSelector(
            plugins   = state.plugins,
            selected  = state.selectedPlugin,
            onSelect  = viewModel::onPluginSelected,
            modifier  = Modifier.fillMaxWidth()
        )

        Box(modifier = Modifier.weight(1f)) {
            CameraPreview(
                onFrameResult = viewModel::onFrameResult,
                modifier      = Modifier.fillMaxSize()
            )
            ProcessingOverlay(
                state    = state,
                modifier = Modifier.fillMaxSize()
            )
            StatsBar(
                text     = statsText(
                    outputType    = state.outputType,
                    keypointCount = state.keypointCount,
                    vectorCount   = state.arrowStartX.size,
                    timeMs        = state.processingTimeMs
                ),
                cpuText  = cpuStatsText(
                    processingCpuTimeMs   = state.processingCpuTimeMs,
                    processCpuLoadPercent = state.processCpuLoadPercent
                ),
                modifier = Modifier
                    .align(Alignment.BottomCenter)
                    .fillMaxWidth()
            )
        }

        ParameterPanel(
            defs               = selectedPluginDefs,
            parameters         = state.parameters,
            onParameterChanged = viewModel::onParameterChanged,
            modifier           = Modifier.fillMaxWidth()
        )
    }
}

/** 出力タイプに応じた統計表示。OVERLAY_IMAGE には件数の概念がないため処理時間だけを出す */
internal fun statsText(outputType: Int, keypointCount: Int, vectorCount: Int, timeMs: Float): String {
    val time = "${timeMs.toInt()} ms"
    return when (outputType) {
        1    -> time
        2    -> "Vectors: $vectorCount  |  $time"
        else -> "Keypoints: $keypointCount  |  $time"
    }
}

/**
 * CPU の負荷の表示。1フレームの CPU の時間と、プロセスの CPU の使用率（1つのコアを 100% とする）を出す。
 * 使用率は、最初の1秒が経つまで分からないので、そのあいだは "--" を出す。
 */
internal fun cpuStatsText(processingCpuTimeMs: Float, processCpuLoadPercent: Float?): String {
    val cpuLoadText = processCpuLoadPercent?.let { "${it.toInt()}%" } ?: "--"
    return "CPU ${processingCpuTimeMs.toInt()} ms/frame  |  process $cpuLoadText (1 core = 100%)"
}

@Composable
private fun StatsBar(
    text: String,
    cpuText: String,
    modifier: Modifier = Modifier
) {
    Surface(
        color    = Color.Black.copy(alpha = 0.55f),
        modifier = modifier
    ) {
        Column(modifier = Modifier.padding(horizontal = 16.dp, vertical = 4.dp)) {
            Text(
                text  = text,
                color = Color.White,
                style = MaterialTheme.typography.bodySmall
            )
            Text(
                text  = cpuText,
                color = Color.White.copy(alpha = 0.8f),
                style = MaterialTheme.typography.labelSmall
            )
        }
    }
}
