package com.dubinstante.app

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch

/**
 * Collapses bursts of seek requests (slider / band drag) into at most one
 * `apply` call per [intervalMs]; only the latest target is applied.
 */
class SeekCoalescer(
    private val scope: CoroutineScope,
    private val intervalMs: Long = 50L,
    private val apply: (Long) -> Unit
) {
    private var pending: Long? = null
    private var job: Job? = null

    fun request(ms: Long) {
        pending = ms
        if (job?.isActive == true) return
        job = scope.launch {
            while (true) {
                val target = pending ?: break
                pending = null
                apply(target)
                delay(intervalMs)
            }
        }
    }

    fun flush(ms: Long) {
        job?.cancel()
        pending = null
        apply(ms)
    }
}
