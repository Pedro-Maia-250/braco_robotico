package com.lunarvoid;

import java.nio.ByteBuffer;
import java.util.concurrent.BlockingQueue;
import java.util.concurrent.LinkedBlockingQueue;

import org.lwjgl.glfw.GLFW;

import com.fazecast.jSerialComm.SerialPort;

public class App {

    private static final int BOTAO_TIRO = 0;
    private static final int BOTAO_ESQUERDA = 17;
    private static final int BOTAO_DIREITA = 15;
    private static final int BOTAO_SAIR = 13;

    private static boolean tiro = false;
    private static boolean esquerda = false;
    private static boolean direita = false;

    private static volatile boolean parar = false;
    
    private static SerialPort porta = SerialPort.getCommPort("COM5");
    
    private static final BlockingQueue<String> filaEventos = new LinkedBlockingQueue<>();
    
    public static void main(String[] args) throws Exception {
        
        porta.setBaudRate(9600);

        // Timeout semi-blocking (muito importante)
        porta.setComPortTimeouts(
                SerialPort.TIMEOUT_READ_SEMI_BLOCKING,
                100,
                0
        );

        if (!porta.openPort()) {
            System.out.println("Erro ao abrir a porta!");
            return;
        }

        if (!GLFW.glfwInit()) {
            throw new IllegalStateException("Falha ao iniciar GLFW");
        }

        Thread processadorEventos = new Thread(() -> {

            while (!parar || !filaEventos.isEmpty()) {

                try {

                    String evento = filaEventos.take();

                    String msg = evento + "\n";
                    
                    porta.writeBytes(msg.getBytes(), msg.length());

                    System.out.println(evento);

                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                }
            }

        });

        processadorEventos.start();

        while (!parar) {

            GLFW.glfwPollEvents();

            ByteBuffer botoes = GLFW.glfwGetJoystickButtons(GLFW.GLFW_JOYSTICK_1);

            if (botoes != null) {

                processarTiro(botoes);
                processarEsquerda(botoes);
                processarDireita(botoes);
                processarSaida(botoes);
            }

            Thread.sleep(1);
        }

        processadorEventos.interrupt();
        processadorEventos.join();

        GLFW.glfwTerminate();
    }

    private static void processarTiro(ByteBuffer botoes) throws InterruptedException {

        if (botoes.limit() <= BOTAO_TIRO) {
            return;
        }

        boolean pressionado = botoes.get(BOTAO_TIRO) == GLFW.GLFW_PRESS;

        if (pressionado && !tiro) {

            filaEventos.put("TIRO");

            tiro = true;
        }

        if (!pressionado && tiro) {
            tiro = false;
        }
    }

    private static void processarEsquerda(ByteBuffer botoes) throws InterruptedException {

        if (botoes.limit() <= BOTAO_ESQUERDA) {
            return;
        }

        boolean pressionado = botoes.get(BOTAO_ESQUERDA) == GLFW.GLFW_PRESS;

        if (pressionado && !esquerda) {

            filaEventos.put("INICIAR_ESQUERDA");

            esquerda = true;
        }

        if (!pressionado && esquerda) {

            filaEventos.put("FINALIZAR_ESQUERDA");

            esquerda = false;
        }
    }

    private static void processarDireita(ByteBuffer botoes) throws InterruptedException {

        if (botoes.limit() <= BOTAO_DIREITA) {
            return;
        }

        boolean pressionado = botoes.get(BOTAO_DIREITA) == GLFW.GLFW_PRESS;

        if (pressionado && !direita) {

            filaEventos.put("INICIAR_DIREITA");

            direita = true;
        }

        if (!pressionado && direita) {

            filaEventos.put("FINALIZAR_DIREITA");

            direita = false;
        }
    }

    private static void processarSaida(ByteBuffer botoes) {

        if (botoes.limit() <= BOTAO_SAIR) {
            return;
        }

        boolean pressionado = botoes.get(BOTAO_SAIR) == GLFW.GLFW_PRESS;

        if (pressionado) {
            parar = true;
        }
    }
}