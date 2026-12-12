package org.godotengine.editor

import android.app.Activity
import android.content.Intent
import android.graphics.Color
import android.net.Uri
import android.os.Bundle
import android.os.Environment
import android.view.SurfaceHolder
import android.view.SurfaceView
import android.view.WindowManager
import android.widget.FrameLayout
import android.widget.Toast
import com.google.android.filament.Camera as FCamera
import com.google.android.filament.Engine
import com.google.android.filament.EntityManager
import com.google.android.filament.LightManager
import com.google.android.filament.Viewport
import com.google.android.filament.View
import com.google.android.filament.gltfio.AssetLoader
import com.google.android.filament.gltfio.ResourceLoader
import com.google.android.filament.gltfio.UbershaderProvider
import java.io.File
import java.nio.ByteBuffer

/**
 * Renderiza una escena demo con Google Filament (motor nativo real) y la
 * guarda como MP4 en Descargas/Forge 3D/.
 *
 * Recibe por intent (esquema forgefilament://render):
 *   w, h   - resolucion (720, 1080 o 1440 segun ancho)
 *   fps    - imagenes por segundo (24/30/60)
 *   msaa   - 0, 2 o 4
 *   seconds - duracion del render en segundos
 *
 * Filament hace todo el trabajo pesado (PBR, sombras, MSAA); este Activity
 * solo crea el contexto, carga un cubo glTF de assets y codifica a MP4.
 */
class FilamentRenderActivity : Activity() {

    companion object {
        private const val TAG = "ForgeFilamentRender"

        fun start(activity: Activity, width: Int, height: Int, fps: Int, msaa: Int, seconds: Int) {
            val uri = Uri.parse("forgefilament://render?w=$width&h=$height&fps=$fps&msaa=$msaa&seconds=$seconds")
            val intent = Intent(Intent.ACTION_VIEW, uri)
            intent.setClass(activity, FilamentRenderActivity::class.java)
            activity.startActivity(intent)
        }
    }

    private var engine: Engine? = null
    @Volatile
    private var stopRequested = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)

        val width = intent.data?.getQueryParameter("w")?.toIntOrNull() ?: 1280
        val height = intent.data?.getQueryParameter("h")?.toIntOrNull() ?: 720
        val fps = intent.data?.getQueryParameter("fps")?.toIntOrNull() ?: 30
        val msaa = intent.data?.getQueryParameter("msaa")?.toIntOrNull() ?: 2
        val seconds = intent.data?.getQueryParameter("seconds")?.toIntOrNull() ?: 5

        val layout = FrameLayout(this)
        layout.setBackgroundColor(Color.BLACK)
        setContentView(layout)

        val surfaceView = SurfaceView(this)
        layout.addView(surfaceView, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT,
            FrameLayout.LayoutParams.MATCH_PARENT
        ))

        surfaceView.holder.addCallback(object : SurfaceHolder.Callback {
            override fun surfaceCreated(holder: SurfaceHolder) {
                Thread {
                    renderOffscreen(width, height, fps, msaa, seconds)
                }.start()
            }

            override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) {}
            override fun surfaceDestroyed(holder: SurfaceHolder) {
                stopRequested = true
            }
        })
    }

    private fun readAsset(name: String): ByteBuffer {
        val input = assets.open(name)
        val bytes = input.readBytes()
        input.close()
        return ByteBuffer.wrap(bytes)
    }

    private fun renderOffscreen(width: Int, height: Int, fps: Int, msaa: Int, seconds: Int) {
        try {
            val engine = Engine.create()
            this.engine = engine

            val scene = engine.createScene()

            // Cubo de prueba
            val provider = UbershaderProvider(engine)
            val assetLoader = AssetLoader(engine, provider, EntityManager.get())
            val asset = assetLoader.createAsset(readAsset("cube.glb"))
            val resourceLoader = ResourceLoader(engine)
            resourceLoader.loadResources(asset)
            asset.releaseSourceData()
            for (entity in asset.entities) {
                scene.addEntity(entity)
            }

            // Luz direccional
            val lightEntity = EntityManager.get().create()
            val lightInstance = engine.lightManager.create(lightEntity)
            engine.lightManager.setType(lightInstance, LightManager.Type.DIRECTIONAL)
            engine.lightManager.setColor(lightInstance, 0.95f, 0.95f, 0.9f)
            engine.lightManager.setIntensity(lightInstance, 100000.0f)
            engine.lightManager.setDirection(lightInstance, 0.3f, -1.0f, -0.4f)
            engine.lightManager.setShadowCaster(lightInstance, true)
            scene.addEntity(lightEntity)

            // Camara
            val cameraEntity = EntityManager.get().create()
            val camera = engine.createCamera(cameraEntity)
            camera.setProjection(
                45.0, width.toDouble() / height.toDouble(), 0.1, 100.0,
                FCamera.Fov.VERTICAL
            )
            camera.lookAt(0.0, 1.0, 4.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0)

            // Vista
            val view = engine.createView()
            view.setScene(scene)
            view.setCamera(camera)
            view.setViewport(Viewport(0, 0, width, height))
            view.setSampleCount(if (msaa > 0) msaa else 1)

            // Grabar a archivo con MediaCodec + MediaMuxer
            val mimeType = "video/avc"
            val encoder = android.media.MediaCodec.createEncoderByType(mimeType)
            val format = android.media.MediaFormat.createVideoFormat(mimeType, width, height)
            format.setInteger(android.media.MediaFormat.KEY_BIT_RATE, 8_000_000)
            format.setInteger(android.media.MediaFormat.KEY_FRAME_RATE, fps)
            format.setInteger(android.media.MediaFormat.KEY_I_FRAME_INTERVAL, 1)
            format.setInteger(android.media.MediaFormat.KEY_COLOR_FORMAT, android.media.MediaCodecInfo.CodecCapabilities.COLOR_FormatSurface)
            encoder.configure(format, null, null, android.media.MediaCodec.CONFIGURE_FLAG_ENCODE)
            val inputSurface = encoder.createInputSurface()
            encoder.start()

            val swapChain = engine.createSwapChain(inputSurface)
            val renderer = engine.createRenderer()

            val totalFrames = fps * seconds
            val frameNanos = 1_000_000_000L / fps
            val muxer = android.media.MediaMuxer(
                File(filesDir, "forge_render_tmp.mp4").absolutePath,
                android.media.MediaMuxer.OutputFormat.MUXER_OUTPUT_MPEG_4
            )
            var trackIndex = -1
            var muxerStarted = false

            for (i in 0 until totalFrames) {
                if (stopRequested) break
                val t = i.toFloat() / totalFrames * (Math.PI * 2.0f)
                val root = asset.root
                val tm = engine.transformManager
                val inst = tm.getInstance(root)
                val c = Math.cos(t.toDouble()).toFloat()
                val s = Math.sin(t.toDouble()).toFloat()
                tm.setTransform(inst, floatArrayOf(
                    c, 0f, s, 0f,
                    0f, 1f, 0f, 0f,
                    -s, 0f, c, 0f,
                    0f, 0f, 0f, 1f
                ))

                val canRender = renderer.beginFrame(swapChain, i * frameNanos)
                if (canRender) {
                    renderer.render(view)
                    renderer.endFrame()
                }

                val bufferInfo = android.media.MediaCodec.BufferInfo()
                while (true) {
                    val index = encoder.dequeueOutputBuffer(bufferInfo, 10_000L)
                    if (index == android.media.MediaCodec.INFO_TRY_AGAIN_LATER) break
                    if (index == android.media.MediaCodec.INFO_OUTPUT_FORMAT_CHANGED && !muxerStarted) {
                        trackIndex = muxer.addTrack(encoder.outputFormat)
                        muxer.start()
                        muxerStarted = true
                        continue
                    }
                    if (index >= 0) {
                        val outputBuffer = encoder.getOutputBuffer(index)
                        if (muxerStarted && outputBuffer != null) {
                            outputBuffer.position(bufferInfo.offset)
                            outputBuffer.limit(bufferInfo.offset + bufferInfo.size)
                            muxer.writeSampleData(trackIndex, outputBuffer, bufferInfo)
                        }
                        encoder.releaseOutputBuffer(index, false)
                    }
                }
            }

            encoder.signalEndOfInputStream()
            while (true) {
                val bufferInfo = android.media.MediaCodec.BufferInfo()
                val index = encoder.dequeueOutputBuffer(bufferInfo, 10_000L)
                if (index == android.media.MediaCodec.INFO_TRY_AGAIN_LATER) break
                if (index >= 0) {
                    val outputBuffer = encoder.getOutputBuffer(index)
                    if (muxerStarted && outputBuffer != null) {
                        outputBuffer.position(bufferInfo.offset)
                        outputBuffer.limit(bufferInfo.offset + bufferInfo.size)
                        muxer.writeSampleData(trackIndex, outputBuffer, bufferInfo)
                    }
                    encoder.releaseOutputBuffer(index, false)
                }
            }
            encoder.stop()
            encoder.release()
            inputSurface.release()
            muxer.stop()
            muxer.release()

            val destDir = File(Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOWNLOADS), "Forge 3D")
            destDir.mkdirs()
            val dest = File(destDir, "render_${System.currentTimeMillis()}.mp4")
            try {
                File(filesDir, "forge_render_tmp.mp4").copyTo(dest, overwrite = true)
                File(filesDir, "forge_render_tmp.mp4").delete()
            } catch (ignored: Exception) {
                // Se queda en externo app-local aunque falle la copia
            }

            runOnUiThread {
                Toast.makeText(this, "Render guardado: ${dest.absolutePath}", Toast.LENGTH_LONG).show()
                finish()
            }
        } catch (e: Exception) {
            e.printStackTrace()
            runOnUiThread {
                Toast.makeText(this, "Error de render: ${e.message}", Toast.LENGTH_LONG).show()
                finish()
            }
        }
    }

    override fun onDestroy() {
        stopRequested = true
        engine?.let {
            try { it.destroy() } catch (_: Exception) {}
        }
        engine = null
        super.onDestroy()
    }
}
