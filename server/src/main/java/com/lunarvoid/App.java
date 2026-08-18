package com.lunarvoid;

import java.nio.ByteBuffer;
import java.util.concurrent.BlockingQueue;
import java.util.concurrent.LinkedBlockingQueue;

import org.lwjgl.glfw.GLFW;

import com.fazecast.jSerialComm.SerialPort;

public class App {

    private static final Botao a1 = new Botao(17);
    private static final Botao a0 = new Botao(15);
    private static final Botao b1 = new Botao(14);
    private static final Botao b0 = new Botao(16);
    private static final Botao c1 = new Botao(1);
    private static final Botao c0 = new Botao(3);
    private static final Botao d1 = new Botao(7);
    private static final Botao d0 = new Botao(6);
    private static final Botao especial = new Botao(13);
    private static final Botao speed = new Botao(5);

    private static final int BOTAO_SAIR = 12;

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
        }else{
            System.out.println("porta aberta");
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

                processarBotao(botoes, a0, "A0");
                processarBotao(botoes, a1, "A1");

                processarBotao(botoes, b0, "B0");
                processarBotao(botoes, b1, "B1");

                processarBotao(botoes, c0, "C0");
                processarBotao(botoes, c1, "C1");

                processarBotao(botoes, d0, "D0");
                processarBotao(botoes, d1, "D1");

                processarBotao(botoes, especial, "E");
                processarBotao(botoes, speed, "S");

                processarSaida(botoes);
            }

            Thread.sleep(0);
        }

        processadorEventos.interrupt();
        processadorEventos.join();

        GLFW.glfwTerminate();
    }

    private static void processarBotao(ByteBuffer botoes, Botao botao, String evento){
        
        switch (botao.processar(botoes)) {
            case Estado_botao.IGUAL:
                break;
            case Estado_botao.APERTADO:
                    filaEventos.add(evento + "1");
                break;
            case Estado_botao.SOLTO:
                    filaEventos.add(evento + "0");
                break;
        }
    }

    private static void processarSaida(ByteBuffer botoes) throws InterruptedException {

        if (botoes.limit() <= BOTAO_SAIR) {
            return;
        }

        boolean pressionado = botoes.get(BOTAO_SAIR) == GLFW.GLFW_PRESS;

        if (pressionado) {
            filaEventos.add("stop");
            Thread.sleep(500);
            parar = true;
        }
    }
}