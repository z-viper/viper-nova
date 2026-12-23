[![Viper Nova por z-viper](docs/banner.png)](https://github.com/z-viper)

Más proyectos en mi perfil: [github.com/z-viper](https://github.com/z-viper)

# Viper Nova

Juego de naves para Arduboy, con arte, niveles y música propios. Por **z-viper**, con diseño by Liz.

## Qué tiene

- Doce niveles: Niebla, Cumbres, Enjambre, Caverna, Marea, Chatarra, Túnel, Núcleo, Arrecife, Abismo, Tormenta y Corona, cada uno con un jefe al final.
- Recuerda el nivel en que vas: con B en el inicio se retoma desde el comienzo de ese nivel.
- Tres armas que suben de nivel: `V` abanico, `L` láser, `H` misiles que persiguen.
- Objetos: `E` escudo, `B` bomba, corazón = una vida (hay uno seguro en cada nivel).
- Los poderes se recargan solos cada 15 segundos.
- Luz RGB suave que cambia de color.
- Animaciones de escudo, explosiones, puntos flotantes y nivel superado.
- Música, efectos de sonido, pausa y récord guardado en la consola.

## Controles

| Botón | Acción |
|---|---|
| Flechas | Mover la nave |
| A (mantener) | Disparar |
| B (toque) | Usar el poder: bomba, rayo o freno de tiempo |
| B (mantener) | Cambiar de poder |
| Abajo, en el inicio | Brillo de la luz (0 a 3) |
| Izquierda + derecha | Pausa (A para seguir) |
| Arriba, en el inicio | Activar o quitar el sonido |

## Cómo jugarlo

**Sin programar:** descarga `ViperNova.hex` y cárgalo con tu programa de grabación para Arduboy.

**Desde el código:**

1. En Arduino IDE, instala las librerías `Arduboy2` y `ArduboyTones`.
2. Abre `ViperNova/ViperNova.ino`.
3. Elige la placa **Arduino Leonardo** y sube el programa.

## Comentarios

Se agradecen ideas y errores en la pestaña **Issues**. Si te gusta, deja una estrella.

## Licencia

MIT. Puedes usarlo y modificarlo citando a z-viper.

Ilustración de portada generada con IA (Kling AI). El juego, sus gráficos y su música son propios.
