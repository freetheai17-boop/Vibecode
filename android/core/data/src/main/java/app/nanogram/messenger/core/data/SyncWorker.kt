package app.nanogram.messenger.core.data

import android.content.Context
import androidx.work.CoroutineWorker
import androidx.work.WorkerParameters

class SyncWorker(
    context: Context,
    params: WorkerParameters,
) : CoroutineWorker(context, params) {
    override suspend fun doWork(): Result {
        val repo = RepositoryProvider.get(applicationContext)
        return try {
            repo.drainOutbox()
            repo.refreshAll()
            Result.success()
        } catch (_: Exception) {
            Result.retry()
        }
    }
}

object RepositoryProvider {
    @Volatile private var repo: NanogramRepository? = null
    fun install(value: NanogramRepository) { repo = value }
    fun get(context: Context): NanogramRepository =
        repo ?: error("Repository is not ready in ${context.packageName}")
}
