# ESP32 Detector de Movimiento con OTA

Detector de movimiento inteligente basado en ESP32 con actualizaciones automáticas OTA (Over-The-Air) usando GitHub Releases.

## 🚀 Características

- ✅ **Detector PIR** para movimiento
- ✅ **LED indicador** visual
- ✅ **OTA automático** cada 6 horas
- ✅ **Actualizaciones desde GitHub Releases**
- ✅ **Conexión WiFi** estable
- ✅ **Certificados SSL** seguros

## 📋 Componentes necesarios

- **ESP32** (cualquier modelo)
- **Sensor PIR** (HC-SR501)
- **LED** + resistencia 220Ω
- **Cables Dupont**
- **Protoboard**

## 🔌 Conexiones

| Componente | ESP32 Pin | Descripción |
|------------|-----------|-------------|
| PIR VCC    | 3.3V      | Alimentación |
| PIR GND    | GND       | Tierra |
| PIR OUT    | GPIO 12   | Señal digital |
| LED +      | GPIO 25   | A través de resistencia 220Ω |
| LED -      | GND       | Tierra |

## ⚙️ Configuración

### 1. WiFi
Edita en `src/main.c`:
```c
#define WIFI_SSID      "TU_RED_WIFI"
#define WIFI_PASS      "TU_CONTRASEÑA"
```

### 2. GitHub OTA
La URL OTA se genera automáticamente:
```
https://github.com/TU_USUARIO/esp32-detector-ota/releases/latest/download/firmware.bin
```

## 📦 Releases

### Versión actual: v1.0.0
- ✅ Detector PIR básico
- ✅ OTA con GitHub Releases
- ✅ Indicador LED
- ✅ Conexión WiFi estable

### Próximas versiones
- 🔄 v1.1.0: Sensor de temperatura
- 🔄 v1.2.0: Notificaciones push
- 🔄 v2.0.0: Interface web

## 🚀 Cómo usar

### 1. Compilar y flashear inicial
```bash
# Con PlatformIO
pio run --target upload

# Con Arduino IDE
# Compilar y subir normalmente
```

### 2. Crear Release con firmware
1. Compila tu proyecto
2. Ve a **Releases** en GitHub
3. **Create new release**
4. Sube el archivo `firmware.bin`
5. ¡El ESP32 se actualizará automáticamente!

## 📊 Logs del sistema

El ESP32 muestra información útil por el puerto serie:

```
🚀 === DETECTOR IoT + GITHUB RELEASES OTA ===
📦 GitHub: https://github.com/usuario/esp32-detector-ota/releases/latest/download/firmware.bin
🔐 Certificado: DigiCert (GitHub)
✅ WiFi configurado, conectando...
🚶 ¡MOVIMIENTO #1 DETECTADO!
📥 Descargando firmware: 45% (2048/4096 bytes)
🎉 ¡OTA exitoso desde GitHub Releases! Reiniciando...
```

## 🛠️ Desarrollo

### Compilar localmente
```bash
git clone https://github.com/TU_USUARIO/esp32-detector-ota.git
cd esp32-detector-ota

# Con PlatformIO
pio run

# Con Arduino IDE
# Abrir src/main.c
```

### Crear nueva versión
1. **Actualiza el código** en `src/main.c`
2. **Compila** y genera `firmware.bin`
3. **Crea nuevo release** en GitHub con el .bin
4. **¡Todos los ESP32 se actualizan automáticamente!**

## 🔧 Solución de problemas

### OTA falla
```
❌ OTA falló: ESP_ERR_HTTP_CONNECT
```
**Solución:**
- Verificar WiFi conectado
- Comprobar que el release existe
- Verificar que el archivo se llama `firmware.bin`

### Sin detección de movimiento
```
🚶 Sin movimientos detectados
```
**Solución:**
- Verificar conexiones PIR
- Esperar 2-3 minutos para calibración del sensor
- Verificar alimentación 3.3V

### WiFi no conecta
```
❌ WiFi connection failed
```
**Solución:**
- Verificar SSID y contraseña
- Usar red 2.4GHz (no 5GHz)
- Verificar señal WiFi fuerte

## 📝 Licencia

MIT License - Usa libremente para proyectos personales y comerciales.

## 🤝 Contribuir

1. Fork este repositorio
2. Crea una rama para tu feature (`git checkout -b nueva-funcionalidad`)
3. Commit tus cambios (`git commit -am 'Agregar nueva funcionalidad'`)
4. Push a la rama (`git push origin nueva-funcionalidad`)
5. Crea un Pull Request

## 📞 Soporte

Si tienes problemas:

1. **Revisa los logs** por puerto serie
2. **Verifica las conexiones** físicas
3. **Comprueba la configuración** WiFi
4. **Crea un Issue** en GitHub con los logs completos

---

**Hecho con ❤️ para la comunidad ESP32**