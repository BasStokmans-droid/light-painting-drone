package com.lightpaintingdrone.bridge

import android.app.Application
import android.content.Context

class BridgeApplication : Application() {
    override fun attachBaseContext(base: Context) {
        super.attachBaseContext(base)
        // DJI SDK 4.x loads its own classes at startup; this must run before anything touches the SDK.
        // (Called com.secneo.sdk.Helper before SDK 4.18.)
        com.cySdkyc.clx.Helper.install(this)
    }
}
