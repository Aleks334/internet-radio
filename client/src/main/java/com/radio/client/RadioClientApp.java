package com.radio.client;

import java.io.IOException;
import javafx.application.Application;
import javafx.fxml.FXMLLoader;
import javafx.scene.Scene;
import javafx.stage.Stage;

public class RadioClientApp extends Application {

    private static final String MAIN_VIEW = "main-view.fxml";

    @Override
    public void start(Stage stage) throws IOException {
        FXMLLoader loader = new FXMLLoader(RadioClientApp.class.getResource(MAIN_VIEW));
        stage.setScene(new Scene(loader.load(), 640, 480));
        stage.setTitle("Internet radio client");
        stage.show();
    }

    public static void main(String[] args) {
        launch(args);
    }
}
