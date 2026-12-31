package com.hanzitong.cvlab.ui

import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Slider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.unit.dp
import com.hanzitong.cvlab.viewmodel.ParameterDef
import kotlin.math.roundToInt

@Composable
fun ParameterPanel(
    defs: List<ParameterDef>,
    parameters: Map<String, Float>,
    onParameterChanged: (String, Float) -> Unit,
    modifier: Modifier = Modifier
) {
    LazyColumn(
        modifier            = modifier.heightIn(max = 260.dp),
        contentPadding      = PaddingValues(horizontal = 16.dp, vertical = 6.dp),
        verticalArrangement = Arrangement.spacedBy(0.dp)
    ) {
        items(defs, key = { it.key }) { def ->
            ParameterSliderRow(
                def           = def,
                value         = parameters[def.key] ?: def.default,
                onValueChange = { onParameterChanged(def.key, it) }
            )
        }
    }
}

@Composable
private fun ParameterSliderRow(
    def: ParameterDef,
    value: Float,
    onValueChange: (Float) -> Unit
) {
    // %.4g は、有効数字4桁で書く。0.00001 のような小さい値も、0.0000 にならずに読める
    val displayValue = if (def.isInteger) value.roundToInt().toString() else "%.4g".format(value)

    // 1目盛りの大きさ。0 なら、スライダーは連続に動く
    val sliderStepSize: Float = when {
        def.sliderStep > 0f -> def.sliderStep
        def.isInteger       -> 1f
        else                -> 0f
    }
    // Slider の steps は、両端を除いた目盛りの数である（3〜7 を 2 刻みなら、5 の1つ）
    val steps: Int = if (sliderStepSize > 0f) {
        val stepCountBetweenEnds = ((def.max - def.min) / sliderStepSize).roundToInt()
        if (stepCountBetweenEnds in 1..200) stepCountBetweenEnds - 1 else 0
    } else {
        0
    }

    Column(modifier = Modifier.padding(vertical = 2.dp)) {
        Row(
            modifier              = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween
        ) {
            Text(
                text  = def.displayName,
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurface
            )
            Text(
                text  = displayValue,
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.primary
            )
        }

        Slider(
            value         = value,
            onValueChange = { raw ->
                // Slider は 30.999998 のような値を返すことがあるため、切り捨てではなく四捨五入する
                val snapped = if (sliderStepSize > 0f) {
                    def.min + ((raw - def.min) / sliderStepSize).roundToInt() * sliderStepSize
                } else {
                    raw
                }
                onValueChange(snapped)
            },
            valueRange = def.min..def.max,
            steps      = steps,
            modifier   = Modifier
                .fillMaxWidth()
                .semantics { contentDescription = "${def.displayName} slider" }
        )
    }
}
