package app.nanogram.messenger.core.data

import android.content.Context
import androidx.room.Room
import androidx.work.Constraints
import androidx.work.ExistingPeriodicWorkPolicy
import androidx.work.NetworkType
import androidx.work.PeriodicWorkRequestBuilder
import androidx.work.WorkManager
import app.nanogram.messenger.core.database.NanogramDatabase
import app.nanogram.messenger.core.network.NanogramApi
import dagger.Module
import dagger.Provides
import dagger.hilt.InstallIn
import dagger.hilt.android.qualifiers.ApplicationContext
import dagger.hilt.components.SingletonComponent
import java.util.concurrent.TimeUnit
import javax.inject.Singleton

@Module
@InstallIn(SingletonComponent::class)
object DataModule {
    @Provides @Singleton
    fun database(@ApplicationContext context: Context): NanogramDatabase =
        Room.databaseBuilder(context, NanogramDatabase::class.java, "nanogram.db").build()

    @Provides @Singleton
    fun api(): NanogramApi = NanogramApi()

    @Provides @Singleton
    fun session(@ApplicationContext context: Context) = SessionStore(context)

    @Provides @Singleton
    fun prefs(@ApplicationContext context: Context) = PrefsStore(context)

    @Provides @Singleton
    fun repository(
        @ApplicationContext context: Context,
        db: NanogramDatabase,
        api: NanogramApi,
        session: SessionStore,
    ): NanogramRepository {
        val repo = NanogramRepository(context, db, api, session)
        RepositoryProvider.install(repo)
        val request = PeriodicWorkRequestBuilder<SyncWorker>(15, TimeUnit.MINUTES)
            .setConstraints(Constraints.Builder().setRequiredNetworkType(NetworkType.CONNECTED).build())
            .build()
        WorkManager.getInstance(context).enqueueUniquePeriodicWork(
            "nanogram-sync",
            ExistingPeriodicWorkPolicy.KEEP,
            request,
        )
        return repo
    }
}
