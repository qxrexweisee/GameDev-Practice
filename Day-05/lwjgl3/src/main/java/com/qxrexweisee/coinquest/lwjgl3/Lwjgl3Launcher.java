
package com.qxrexweisee.coinquest.lwjgl3;

import com.badlogic.gdx.backends.lwjgl3.Lwjgl3Application;
import com.badlogic.gdx.backends.lwjgl3.Lwjgl3ApplicationConfiguration;
import com.badlogic.gdx.scenes.scene2d.utils.UIUtils;
import org.lwjgl.glfw.GLFW;
import com.qxrexweisee.coinquest.CoinQuest;

public class Lwjgl3Launcher {

    public static void main(String[] args) {
        if (StartupHelper.startNewJvmIfRequired()) return;

        if (UIUtils.isLinux) {
            String display = System.getenv("DISPLAY");
            if (display != null && !display.isEmpty()) {
                GLFW.glfwInitHint(
                    GLFW.GLFW_PLATFORM,
                    GLFW.GLFW_PLATFORM_X11
                );
            }
        }

        createApplication();
    }

    private static Lwjgl3Application createApplication() {
        return new Lwjgl3Application(
            new CoinQuest(),
            getDefaultConfiguration()
        );
    }

    private static Lwjgl3ApplicationConfiguration getDefaultConfiguration() {
        Lwjgl3ApplicationConfiguration configuration =
            new Lwjgl3ApplicationConfiguration();

        configuration.setTitle("CoinQuest");
        configuration.useVsync(true);
        configuration.setForegroundFPS(60);
        configuration.setWindowedMode(1280, 720);
        configuration.setResizable(true);

        return configuration;
    }
}
