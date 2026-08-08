package com.lunarvoid;

import java.nio.ByteBuffer;

import org.lwjgl.glfw.GLFW;

public class Botao {
    
    private int nb = -1;
    private boolean es = false;

    public Botao(int nb){
        this.nb = nb;
    }

    public Estado_botao processar(ByteBuffer botoes){
        if (botoes.limit() <= nb) {
            throw new RuntimeException("Falha botão " + nb + " não existe");
        }

        boolean pressionado = botoes.get(nb) == GLFW.GLFW_PRESS;

        if(pressionado == es){

            return Estado_botao.IGUAL;

        } else if (pressionado && !es) {

            es = true;
            return Estado_botao.APERTADO;

        } else if (!pressionado && es) {

            es = false;
            return Estado_botao.SOLTO;

        }else{
            return Estado_botao.IGUAL;
        }
    }



}
