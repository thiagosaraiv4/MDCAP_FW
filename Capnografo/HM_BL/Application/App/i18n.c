/**
 * @file i18n.c
 * @brief Tabela central de textos. Ver i18n.h para o porque e para a ressalva
 *        sobre revisao do ingles e do espanhol.
 */

#include "i18n.h"

#include "gui/calHome.h"
#include "gui/calorimeter.h"
#include "gui/calSettings.h"
#include "gui/calAlarms.h"
#include "gui/calService.h"
#include "gui/calCalib.h"
#include "gui/calLicenses.h"
#include "gui/calResults.h"
#include "gui/calPatients.h"
#include "gui/general.h"
#include "gui/calCharts.h"
#include "gui/examList.h"
#include "gui/testFlow.h"


/* A ordem das colunas segue systemLang_t: PORTUGUESE, ENGLISH, SPANISH. */
static const strLang_t str[STR_COUNT] = {
    [STR_BACK]        = {"Voltar",   "Back",   "Volver"},
    [STR_START]       = {"Iniciar",  "Start",  "Iniciar"},
    [STR_CANCEL]      = {"Cancelar", "Cancel", "Cancelar"},
    [STR_YES_NO_PLACEHOLDER] = {"", "", ""},

    /* ----- tela inicial ----- */
    [STR_SUBTITLE] = {"Calorímetro indireto de beira de leito",
                      "Bedside indirect calorimeter",
                      "Calorímetro indirecto de cabecera"},
    [STR_NEW_EXAM] = {"Novo exame", "New exam", "Nuevo examen"},
    [STR_NEW_EXAM_HINT] = {"Cadastro do paciente, calibração e medida.",
                           "Patient details, calibration and measurement.",
                           "Datos del paciente, calibración y medición."},
    [STR_EXAMS] = {"Exames", "Exams", "Exámenes"},
    [STR_EXAMS_HINT] = {"Consultar gravados e exportar CSV.",
                        "Review saved exams and export CSV.",
                        "Consultar guardados y exportar CSV."},
    [STR_SETTINGS_CARD] = {"Ajustes", "Settings", "Ajustes"},
    [STR_SETTINGS_HINT] = {"Intervalo de amostra, brilho e volume.",
                           "Sample interval, brightness and volume.",
                           "Intervalo de muestreo, brillo y volumen."},
    [STR_READY] = {"Equipamento pronto", "Device ready", "Equipo listo"},
    [STR_READY_HINT] = {"Nenhum exame em andamento.",
                        "No exam in progress.",
                        "Ningún examen en curso."},

    /* Os dois estados intermediarios do cartao da tela inicial.
     *
     * "Pronto, confira" e proposital: com alarme tecnico de prioridade baixa ou
     * media o exame PODE comecar — dizer "nao pronto" seria mentira, e mentira
     * que ensina a ignorar o cartao. O que se retira e o visto verde, que
     * afirmava aptidao sem ter conferido nada.
     *
     * A dica aponta para a barra em vez de repetir a mensagem do alarme: a
     * barra ja a exibe oito pixels acima, e dizer a mesma frase duas vezes em
     * cores diferentes e pior que nao dizer, pela IEC 60601-1-8. */
    [STR_READY_CHECK] = {"Pronto - confira o aviso",
                         "Ready - check the alert",
                         "Listo - revise el aviso"},
    [STR_READY_CHECK_HINT] = {"Há um aviso técnico na barra superior.",
                              "There is a technical alert in the top bar.",
                              "Hay un aviso técnico en la barra superior."},
    [STR_NOT_READY] = {"Equipamento não pronto",
                       "Device not ready",
                       "Equipo no listo"},
    [STR_NOT_READY_HINT] = {"Resolva o alarme antes de iniciar um exame.",
                            "Resolve the alarm before starting an exam.",
                            "Resuelva la alarma antes de iniciar un examen."},
    [STR_EXAM_RUNNING] = {"Exame em andamento", "Exam in progress",
                          "Examen en curso"},
    [STR_EXAM_RUNNING_HINT] = {"Toque para voltar a monitoração. A gravação continua.",
                               "Tap to return to monitoring. Recording continues.",
                               "Toque para volver al monitoreo. La grabación continua."},
    /* O exame que o TETO DE 24 H encerrou (P-23, 13/10/2026). Texto proprio,
     * porque "Teste finalizado" diz que alguem finalizou, e aqui ninguem tocou
     * em nada. O da monitoracao e curto: divide a faixa com o cronometro. */
    [STR_AUTO_FINISHED]      = {"Encerrado: limite de 24 h", "Ended: 24 h limit",
                                "Finalizado: límite de 24 h"},
    [STR_AUTO_FINISHED_HOME] = {"Teste encerrado às 24 h", "Test ended at 24 h",
                                "Finalizada a las 24 h"},
    [STR_AUTO_FINISHED_HINT] = {"O exame chegou ao limite de 24 h e foi salvo.",
                                "The exam reached the 24 h limit and was saved.",
                                "El examen llegó al límite de 24 h y se guardó."},
    /* O exame que o reinicio interrompeu (R16-07, decisao D-14 de 16/10/2026),
     * na tela inicial e na lista. A dica junta "Ultima amostra", a data e a
     * hora, e a nota: tem de caber no painel nos tres idiomas (a bateria mede). */
    [STR_INTERRUPTED_HOME] = {"Exame interrompido por reinício",
                              "Exam interrupted by a restart",
                              "Examen interrumpido por reinicio"},
    [STR_INTERRUPTED_LAST] = {"Última amostra", "Last sample", "Última muestra"},
    [STR_INTERRUPTED_NOTE] = {"Não recomeçou.", "Not resumed.", "No se reanudó."},
    [STR_INTERRUPTED]      = {"interrompido", "interrupted", "interrumpido"},
    /* Exame comecado com o relogio sem hora (D-15): no lugar da data, que
     * sairia 00/01/1900. */
    [STR_NO_DATE]          = {"sem data", "no date", "sin fecha"},
    /* Exame cujo cabecalho nao se le (revisao de 24/11/2026, B-1 e B-2): na
     * lista, no lugar da data e do nome, que nao se sabem. */
    [STR_EXAM_DAMAGED]     = {"Exame ilegível (danificado)", "Unreadable exam (damaged)",
                              "Examen ilegible (dañado)"},
    [STR_EXAM_NEWER]       = {"Exame de versão mais nova", "Exam from a newer version",
                              "Examen de versión más nueva"},
    [STR_ONLY_DELETE]      = {"só pode ser apagado", "can only be deleted",
                              "solo se puede borrar"},
    [STR_EXAM_FINISHED] = {"Teste finalizado", "Test finished",
                           "Prueba finalizada"},
    [STR_RESUME_HINT] = {"Toque para voltar a monitoração.",
                         "Tap to return to monitoring.",
                         "Toque para volver al monitoreo."},

    /* Desenho 1b: o painel de estado da tela inicial. */
    [STR_HOME_BATTERY] = {"Bateria", "Battery", "Batería"},
    [STR_HOME_CAL_GAS] = {"Calibração de gás", "Gas calibration",
                          "Calibración de gas"},
    /* Sem "agora": o botao nao calibra, leva aos fatores — ver calEvent()
     * em calHome.c. Prometer a acao e nao entregá-la é pior que o rótulo
     * mais fraco. */
    [STR_HOME_CALIBRATE] = {"Ver calibração", "View calibration",
                            "Ver calibración"},

    /* ----- paciente e modo ----- */
    [STR_PATIENT_TITLE] = {"Paciente e modo de teste", "Patient and test mode",
                           "Paciente y modo de prueba"},
    [STR_ID]     = {"Identificação", "Identification", "Identificación"},
    [STR_DOB]    = {"Data de nascimento", "Date of birth", "Fecha de nacimiento"},
    [STR_WEIGHT] = {"Peso (kg)", "Weight (kg)", "Peso (kg)"},
    [STR_HEIGHT] = {"Altura (cm)", "Height (cm)", "Altura (cm)"},
    [STR_SEX]    = {"Sexo", "Sex", "Sexo"},
    [STR_SEX_UNKNOWN] = {"Não informado", "Not informed", "No informado"},
    [STR_SEX_MALE]    = {"Masculino", "Male", "Masculino"},
    [STR_SEX_FEMALE]  = {"Feminino", "Female", "Femenino"},
    [STR_TEST_MODE]   = {"Modo de teste", "Test mode", "Modo de prueba"},
    [STR_MODE_VENT]   = {"Ventilador", "Ventilator", "Ventilador"},
    [STR_MODE_SPONT]  = {"Espontâneo", "Spontaneous", "Espontáneo"},
    /* SEM canopy: o produto nao tera. Decisao do Thiago em 18/08/2026,
     * confirmada em 19/08 — o modo espontaneo FICA, com mascara. Enquanto
     * a frase citava canopy, ela prometia um acessorio que nao existe. */
    [STR_MODE_HINT] = {"Ventilador: paciente sob ventilação mecânica.\n"
                       "Espontâneo: respiração espontânea com máscara.",
                       "Ventilator: patient on mechanical ventilation.\n"
                       "Spontaneous: spontaneous breathing with mask.",
                       "Ventilador: paciente con ventilación mecánica.\n"
                       "Espontáneo: respiración espontánea con mascarilla."},
    [STR_CONTINUE] = {"Continuar", "Continue", "Continuar"},
    [STR_DOB_INVALID] = {"Data de nascimento inválida - use dd/mm/aaaa. Será gravada em branco.",
                         "Invalid date of birth - use dd/mm/yyyy. It will be saved blank.",
                         "Fecha de nacimiento inválida - use dd/mm/aaaa. Se guardará en blanco."},
    /* SEM quebra de linha manual, e as tres versoes de tamanho parecido.
     *
     * O rotulo tem largura fixa e LV_LABEL_LONG_WRAP, entao quem quebra e o
     * LVGL. Quebra manual aqui foi medida no portugues e sobra no ingles: a
     * versao antiga tinha tres linhas fixas, virava quatro depois do wrap, e a
     * ultima ("unaffected.") saia cortada atras dos botoes — o aviso ficava
     * pela metade justamente no idioma que ninguem revisa.
     *
     * Cabem tres linhas no vao entre "Buscar paciente" e os botoes. Ao mexer
     * nestes textos, conferir na tela em INGLES, que e o mais longo. */
    /* %s e a data do exame de onde peso e altura vieram. Aviso, e nao bloqueio:
     * o paciente de UTI costuma ser o mesmo da vespera — o que se quer e que
     * ninguem use o peso de meses atras SEM TER VISTO que e de meses atras. */
    [STR_ANTHRO_FROM_EXAM] = {"Peso e altura vieram do exame de %s. Confira e toque Continuar.",
                              "Weight and height came from the exam of %s. Check them and tap Continue.",
                              "Peso y altura vienen del examen del %s. Verifique y toque Continuar."},
    [STR_INCOMPLETE] = {"Sem peso, altura, idade ou sexo não há predito de gasto "
                        "energético nem dose por quilo. A medida em si não é afetada.",
                        "Without weight, height, age or sex there is no predicted "
                        "expenditure or dose per kg. The measurement is unaffected.",
                        "Sin peso, altura, edad o sexo no hay gasto predicho ni "
                        "dosis por kg. La medición en sí no se ve afectada."},

    /* ----- calibracao ----- */
    [STR_CALIB_TITLE] = {"Calibração e conexão", "Calibration and connection",
                         "Calibración y conexión"},
    [STR_SENSOR_O2]   = {"Oxigênio (O2)", "Oxygen (O2)", "Oxígeno (O2)"},
    [STR_SENSOR_CO2]  = {"Gás carbônico (CO2)", "Carbon dioxide (CO2)",
                         "Dióxido de carbono (CO2)"},
    [STR_SENSOR_FLOW] = {"Fluxo", "Flow", "Flujo"},
    [STR_CAL_WAITING] = {"Aguardando", "Waiting", "Esperando"},
    [STR_CAL_RUNNING] = {"Em andamento", "In progress", "En curso"},
    [STR_CAL_OK]      = {"OK", "OK", "OK"},
    [STR_CAL_FAIL]    = {"Falha", "Failed", "Fallo"},
    [STR_CAL_IN_PROGRESS] = {"Calibração em andamento", "Calibration in progress",
                             "Calibración en curso"},
    [STR_CAL_REDO]   = {"Calibrar de novo", "Calibrate again",
                        "Calibrar de nuevo"},
    [STR_CAL_PASSED] = {"Calibração aprovada", "Calibration passed",
                        "Calibración aprobada"},
    [STR_CAL_FAILED] = {"Calibração reprovada - verifique as conexões",
                        "Calibration failed - check connections",
                        "Calibración fallida - verifique las conexiones"},
    [STR_CAL_NEED_ALL] = {"O teste só pode começar com os três sensores aprovados.",
                          "The test can only start with all three sensors passed.",
                          "La prueba solo puede comenzar con los tres sensores aprobados."},
    [STR_START_TEST] = {"Iniciar teste", "Start test", "Iniciar prueba"},

    /* ----- monitoracao ----- */
    [STR_MODE_VENT_HDR]  = {"Modo Ventilador", "Ventilator mode", "Modo Ventilador"},
    [STR_MODE_SPONT_HDR] = {"Modo Espontâneo", "Spontaneous mode", "Modo Espontáneo"},
    [STR_COLLECTING]     = {"Coletando dados", "Collecting data", "Recolectando datos"},
    [STR_TEST_DONE]      = {"Teste finalizado", "Test finished", "Prueba finalizada"},
    [STR_READY_TO_START] = {"Pronto para iniciar", "Ready to start", "Listo para iniciar"},
    [STR_SIGNAL_BAD] = {"Sinal comprometido - verifique as conexões",
                        "Signal compromised - check connections",
                        "Señal comprometida - verifique las conexiones"},
    [STR_HOME]   = {"Início", "Home", "Inicio"},
    [STR_ABORT]  = {"Abortar", "Abort", "Abortar"},
    [STR_INFO]   = {"Info", "Info", "Info"},
    /* "Marcar evento" e nao "Marcador de evento": e botao, e botao diz o que
     * faz. Encurtou junto com a mudanca de layout de 17/09/2026, quando ele
     * passou de 230 px de rodape para ~170 na coluna da direita. */
    [STR_MARKER] = {"Marcar evento", "Mark event", "Marcar evento"},
    [STR_MARKER_NEXT] = {"marcador na próxima amostra", "marker on next sample",
                         "marcador en la próxima muestra"},
    [STR_MARKER_NEED_REC] = {"grave o exame para marcar", "record the exam to mark",
                             "grabe el examen para marcar"},

    /* ----- nota do marcador de evento -----
     *
     * "Anotar" e nao "Salvar" no botao: o marcador JA esta gravado quando este
     * painel abre, e um botao "Salvar" ao lado de "Sem nota" sugere que fechar
     * sem salvar perderia a marcacao. Perde so o texto. */
    [STR_NOTE_TITLE] = {"Nota do evento", "Event note", "Nota del evento"},
    [STR_NOTE_HINT]  = {"O marcador já foi registrado. A nota é opcional e sai no CSV.",
                        "The marker is already recorded. The note is optional and goes to the CSV.",
                        "El marcador ya está registrado. La nota es opcional y sale en el CSV."},
    [STR_NOTE_SAVE]  = {"Anotar", "Add note", "Anotar"},
    [STR_NOTE_SKIP]  = {"Sem nota", "No note", "Sin nota"},
    /* Confirmacao de abortar (R-8, decisao D-5 de 25/09/2026). A pergunta e os
     * dois botoes tem os textos da decisao. "Manter" a esquerda e neutro,
     * "Descartar" a direita e vermelho, como no dialogo de apagar da lista. */
    [STR_ABORT_ASK]      = {"Deseja realmente cancelar este exame?",
                            "Do you really want to cancel this exam?",
                            "¿Desea realmente cancelar este examen?"},
    [STR_ABORT_WARN_SUB] = {"A gravação em curso será apagada e não ficará salva.",
                            "The recording in progress will be erased and will not be saved.",
                            "La grabación en curso se borrará y no quedará guardada."},
    [STR_ABORT_KEEP]     = {"Manter Exame", "Keep Exam", "Mantener Examen"},
    [STR_ABORT_DISCARD]  = {"Descartar Exame", "Discard Exam", "Descartar Examen"},
    /* A confirmacao do "Repetir exame" (decisao 3): o nome vai na pergunta. */
    [STR_REPEAT_ASK]      = {"Repetir o exame de %s?", "Repeat the exam for %s?",
                             "¿Repetir el examen de %s?"},
    [STR_REPEAT_WARN]     = {"Confira o paciente antes de repetir.",
                             "Check the patient before repeating.",
                             "Verifique el paciente antes de repetir."},
    [STR_REPEAT_WARN_SUB] = {"O exame novo é gravado com este cadastro e sem nova calibração.",
                             "The new exam uses this registration, with no new calibration.",
                             "El examen nuevo usa este registro, sin nueva calibración."},
    /* O acesso aos limites com o exame gravando (decisao 4). */
    [STR_LIMITS_BTN]      = {"Limites", "Limits", "Límites"},
    [STR_NOTE_SAVED] = {"Nota registrada", "Note recorded", "Nota registrada"},
    [STR_NOTE_FULL]  = {"Limite de notas do exame atingido",
                        "Exam note limit reached",
                        "Límite de notas del examen alcanzado"},
    [STR_NOTE_FAILED] = {"Não foi possível gravar a nota",
                         "Could not record the note",
                         "No se pudo registrar la nota"},

    /* Botao que abre as tendencias arrastaveis do exame ja gravado.
     * "Tendencias" e nao "Graficos": o que se vai olhar la e a serie ao
     * longo do tempo, e o resultado tambem tem um grafico. */
    [STR_TRENDS] = {"Tendências", "Trends", "Tendencias"},
    /* Ultimo nivel de afastamento: o exame inteiro, seja ele de meia
     * hora ou de uma semana. Curto de proposito — divide um botao de
     * 110 px com "1440 min", que e o nivel vizinho. */
    [STR_SPAN_ALL] = {"tudo", "all", "todo"},

    /* ----- tipo de exame -----
     *
     * ORTOGONAL ao modo: uma coisa e por onde o paciente respira, outra e
     * por quanto tempo se mede. Um continuo com mascara nao existe na
     * pratica, mas quem decide isso e a clinica e nao a tela. */
    [STR_EXAM_TYPE] = {"Tipo de exame", "Exam type", "Tipo de examen"},
    [STR_TYPE_SPOT] = {"Pontual", "Spot", "Puntual"},
    [STR_TYPE_CONT] = {"Contínuo", "Continuous", "Continuo"},
    [STR_TYPE_HINT] = {"Pontual: medida de dezenas de minutos.\n"
                       "Contínuo: até o paciente sair do leito.",
                       "Spot: a measurement of tens of minutes.\n"
                       "Continuous: until the patient leaves the bed.",
                       "Puntual: medición de decenas de minutos.\n"
                       "Continuo: hasta que el paciente deje la cama."},
    [STR_START_REC]    = {"Iniciar gravação", "Start recording", "Iniciar grabación"},
    /* Encurtado em 17/09/2026 pelo mesmo motivo do STR_MARKER. Finalizar o
     * teste JA salva — a barra dupla anunciava duas acoes onde ha uma. */
    [STR_SAVE_FINISH]  = {"Finalizar teste", "Finish test",
                          "Finalizar prueba"},
    /* "Repetir", e nao "Novo" (decisao 3 do RT, 18/11/2026, AUD-CORE-APP-009):
     * o da tela inicial leva ao cadastro; este grava de novo o mesmo paciente,
     * sem cadastro nem calibracao, e agora so depois de confirmar o nome. */
    [STR_NEW_EXAM_BTN] = {"Repetir exame", "Repeat exam", "Repetir examen"},
    /* O MAG zera a camara depois do exame e recusa o proximo enquanto isso
     * (decisao do RT, 01/12/2026). */
    [STR_MAG_WAIT_BTN] = {"Aguarde, zerando", "Wait, zeroing", "Espere, en cero"},
    [STR_MAG_BUSY]     = {"Analisador ocupado: aguarde", "Analyzer busy: please wait",
                          "Analizador ocupado: espere"},
    [STR_MAG_NO_REPLY] = {"Analisador não confirmou o fim", "Analyzer did not confirm the end",
                          "El analizador no confirmó el fin"},
    [STR_SUBSTRATES]   = {"SUBSTRATOS", "SUBSTRATES", "SUSTRATOS"},
    [STR_FAT]  = {"GORD", "FAT", "GRASA"},
    [STR_CARB] = {"CARB", "CARB", "CARB"},
    [STR_PROT_NA] = {"PROT n/d", "PROT n/a", "PROT n/d"},
    /* O quinto arco e o painel do nitrogenio (D-20, 27/10/2026). "PROT" nas
     * tres linguas, como "CARB": e a sigla que o desenho traz. */
    [STR_PROT]       = {"PROT", "PROT", "PROT"},
    [STR_UREN_TITLE] = {"Nitrogênio urinário", "Urinary nitrogen", "Nitrógeno urinario"},
    [STR_UREN_UNIT]  = {"g/24 h", "g/24 h", "g/24 h"},
    [STR_UREN_HINT]  = {"Da urina de 24 h. Com ele, o PROT entra na composição.",
                        "From the 24 h urine. With it, PROT enters the composition.",
                        "De la orina de 24 h. Con él, PROT entra en la composición."},
    [STR_UREN_RANGE] = {"Entre 0,5 e 60 g/24 h", "Between 0.5 and 60 g/24 h",
                        "Entre 0,5 y 60 g/24 h"},
    [STR_UREN_SAVE]  = {"Salvar", "Save", "Guardar"},
    [STR_UREN_REMOVE] = {"Remover", "Remove", "Quitar"},
    [STR_UREN_OLD]   = {"Exame em formato antigo: não guarda o nitrogênio",
                        "Exam in an old format: cannot store nitrogen",
                        "Examen en formato antiguo: no guarda el nitrógeno"},
    [STR_UREN_FAIL]  = {"Falha ao gravar o nitrogênio", "Failed to save nitrogen",
                        "Error al grabar el nitrógeno"},
    [STR_UREN_BTN]   = {"Nitrogênio", "Nitrogen", "Nitrógeno"},

    /* Curtos de proposito: a linha de identificacao tem 452 px para cinco
     * pares, e o rotulo da tela de cadastro traz a unidade dentro dele
     * ("Peso (kg)") — aqui a unidade ja esta no valor, "65 kg". */
    [STR_HDR_PATIENT] = {"Paciente", "Patient", "Paciente"},
    [STR_HDR_AGE]     = {"Idade", "Age", "Edad"},
    [STR_HDR_HEIGHT]  = {"Altura", "Height", "Altura"},
    [STR_HDR_WEIGHT]  = {"Peso", "Weight", "Peso"},
    [STR_PRED_NA]  = {"predito indisponível", "predicted unavailable",
                      "predicho no disponible"},
    [STR_PRED_PCT] = {"do predito", "of predicted", "de lo predicho"},
    /* No resultado vem com a sigla da equacao (decisao 5, 18/11/2026) e divide
     * a linha com a composicao do RQ, que comeca em x = 214: por extenso, em
     * ingles e espanhol, invadia ("de lo predicho (Schofield)" ia a x = 228).
     * O caso "decisao 5: a linha do predito ... nao invade" mede. */
    [STR_PRED_PCT_RES] = {"do predito", "of pred.", "del pred."},
    [STR_RQ_NORMAL] = {"normal 0,70-1,00", "normal 0.70-1.00", "normal 0,70-1,00"},

    /* ----- painel de informacoes ----- */
    [STR_INFO_PATIENT] = {"PACIENTE", "PATIENT", "PACIENTE"},
    [STR_INFO_NOT_ID]  = {"não identificado", "not identified", "no identificado"},
    [STR_INFO_AGE]     = {"anos", "years", "años"},
    [STR_INFO_NO_AGE]  = {"idade não informada", "age not informed",
                          "edad no informada"},
    [STR_INFO_ENERGY]  = {"GASTO ENERGÉTICO", "ENERGY EXPENDITURE",
                          "GASTO ENERGÉTICO"},
    [STR_INFO_MEASURED]  = {"Medido", "Measured", "Medido"},
    [STR_INFO_PREDICTED] = {"Predito", "Predicted", "Predicho"},
    [STR_INFO_PRED_NOTE] = {"Predito por Harris-Benedict é referência, não meta:\n"
                            "é por ele ser pouco confiável no paciente crítico\n"
                            "que se mede.",
                            "Harris-Benedict prediction is a reference, not a target:\n"
                            "measuring exists because it is unreliable in the\n"
                            "critically ill.",
                            "Lo predicho por Harris-Benedict es referencia, no meta:\n"
                            "se mide precisamente porque es poco fiable en el\n"
                            "paciente crítico."},
    [STR_INFO_PRED_MISSING] = {"Predito indisponível: falta idade,\npeso, altura ou sexo no cadastro.",
                               "Predicted unavailable: age, weight,\nheight or sex missing.",
                               "Predicho no disponible: falta edad,\npeso, altura o sexo."},
    [STR_INFO_EXAM]     = {"EXAME", "EXAM", "EXAMEN"},
    [STR_INFO_ELAPSED]  = {"Decorrido", "Elapsed", "Transcurrido"},
    [STR_INFO_INTERVAL] = {"Intervalo", "Interval", "Intervalo"},
    [STR_INFO_MARKERS]  = {"Marcadores gravados", "Markers recorded",
                           "Marcadores grabados"},
    /* O RESUMO DIARIO usa titulos em caixa normal, como o desenho, e por isso
     * tem os proprios: STR_INFO_ENERGY em maiusculas continua servindo a
     * legenda dos graficos ampliados e a celula da tela de resultado. */
    [STR_DAILY_TITLE]   = {"Resumo diário", "Daily summary", "Resumen diario"},
    [STR_DAILY_HINT]    = {"Selecione uma data para visualizar", "Select a date to view",
                           "Seleccione una fecha para ver"},
    [STR_DAILY_ENERGY]  = {"Gasto energético", "Energy expenditure", "Gasto energético"},
    [STR_DAILY_EXAM]    = {"Exame", "Exam", "Examen"},
    [STR_DAILY_QUALITY] = {"Qualidade da medida", "Measurement quality",
                           "Calidad de la medición"},
    /* %s e a equacao ESCOLHIDA nos ajustes. O texto antigo (STR_INFO_PRED_NOTE)
     * escrevia "Harris-Benedict" fixo desde antes de existirem seis equacoes
     * selecionaveis — com Mifflin escolhida, o painel nomeava a errada. */
    [STR_DAILY_PRED_NOTE] = {"%s é referência, não meta. Sua baixa confiabilidade no paciente crítico é o motivo para medir.",
                             "%s is a reference, not a target. Its poor reliability in the critically ill is why we measure.",
                             "%s es referencia, no meta. Su baja fiabilidad en el paciente crítico es el motivo para medir."},
    [STR_DAILY_VALID]   = {"Amostras válidas", "Valid samples", "Muestras válidas"},
    [STR_DAILY_STEADY]  = {"estável", "steady", "estable"},
    /* Exame sem data (relogio sem hora valida): os dias viram "Dia 1", "Dia 2".
     * Nunca se inventa data. */
    [STR_DAILY_DAY_N]   = {"Dia", "Day", "Día"},
    [STR_DAILY_TODAY]   = {"Hoje", "Today", "Hoy"},
    [STR_DAILY_NOW]     = {"agora", "now", "ahora"},
    [STR_INFO_QUALITY]  = {"QUALIDADE DA MEDIDA", "MEASUREMENT QUALITY",
                           "CALIDAD DE LA MEDICIÓN"},
    [STR_INFO_VARIATION] = {"Variação", "Variation", "Variación"},
    [STR_INFO_STEADY]     = {"Estado estacionário atingido", "Steady state reached",
                             "Estado estacionario alcanzado"},
    [STR_INFO_NOT_STEADY] = {"Fora do estado estacionário", "Not in steady state",
                             "Fuera del estado estacionario"},
    [STR_INFO_SIGNAL_OK]  = {"Sinal dentro da faixa plausível",
                             "Signal within plausible range",
                             "Señal dentro del rango plausible"},
    [STR_INFO_SIGNAL_BAD] = {"Sinal comprometido", "Signal compromised",
                             "Señal comprometida"},
    [STR_CLOSE] = {"Fechar", "Close", "Cerrar"},

    /* ----- exames ----- */
    [STR_EXAMS_TITLE] = {"Exames salvos", "Saved exams", "Exámenes guardados"},
    [STR_NO_EXAMS] = {"Nenhum exame gravado ainda.", "No exams recorded yet.",
                      "Ningún examen grabado aún."},
    [STR_EXPORT_CSV] = {"Exportar CSV", "Export CSV", "Exportar CSV"},
    [STR_EXPORTED]   = {"Exportado", "Exported", "Exportado"},
    [STR_EXPORT_FAIL] = {"Falha ao exportar - verifique o pendrive",
                         "Export failed - check the USB drive",
                         "Fallo al exportar - verifique la memoria USB"},
    [STR_UNIDENTIFIED] = {"sem identificação", "unidentified", "sin identificación"},
    [STR_MIN_SHORT] = {"min", "min", "min"},
    [STR_SEC_SHORT] = {"s", "s", "s"},
    [STR_HOUR_SHORT] = {"h", "h", "h"},
    [STR_DAY_SHORT] = {"d", "d", "d"},

    /* ----- barra de status e desligamento ----- */
    [STR_NO_PATIENT] = {"Sem paciente", "No patient", "Sin paciente"},
    /* Sufixo do nome na barra de status: "Joao  -  gravando". Fica separado do
     * nome porque o nome nao traduz e este pedaco sim. */
    [STR_RECORDING] = {"gravando", "recording", "grabando"},
    [STR_SHUTTING_DOWN] = {"Desligando...", "Shutting down...", "Apagando..."},

    /* Legenda do grafico metabolico. "kcal/d" nas celulas continua literal:
     * ali e simbolo de unidade, igual em qualquer idioma. */
    [STR_KCAL_DAY] = {"kcal/dia", "kcal/day", "kcal/día"},

    /* ----- configuracoes ----- */
    [STR_SETTINGS_TITLE]  = {"Configurações", "Settings", "Configuración"},
    [STR_SAMPLE_INTERVAL] = {"Intervalo entre amostras", "Sample interval",
                             "Intervalo entre muestras"},
    /* 16 KB e nao 8: uma hora a 10 s sao 360 amostras de 44 B mais o
     * cabecalho de 104 = 15.944 B. O numero antigo era o de MEIA hora, e numa
     * legenda que existe para a escolha ser informada isso e o defeito
     * inteiro. Conferido contra arquivo em disco. */
    [STR_SAMPLE_HINT] = {"Define a resolução da tendência e o tamanho do exame.\n"
                         "A 10 s, uma hora ocupa cerca de 16 KB.",
                         "Sets trend resolution and exam size.\n"
                         "At 10 s, one hour takes about 16 KB.",
                         "Define la resolución de la tendencia y el tamaño del examen.\n"
                         "A 10 s, una hora ocupa unos 16 KB."},
    [STR_AVG_INTERVAL] = {"Intervalo de média", "Averaging interval",
                          "Intervalo de promedio"},
    [STR_BRIGHTNESS] = {"Brilho", "Brightness", "Brillo"},
    [STR_VOLUME]     = {"Volume do alarme", "Alarm volume", "Volumen de alarma"},
    [STR_ALARM_CANNOT_MUTE] = {"O alarme não pode ser silenciado por configuração.",
                               "The alarm cannot be muted by configuration.",
                               "La alarma no puede silenciarse por configuración."},
    [STR_DATETIME_LANG] = {"Data, hora e idioma", "Date, time and language",
                           "Fecha, hora e idioma"},
    [STR_OPEN_GENERAL] = {"Abrir ajustes gerais", "Open general settings",
                          "Abrir ajustes generales"},
    [STR_ALARM_LIMITS] = {"Limites de alarme", "Alarm limits", "Límites de alarma"},
    [STR_SERVICE_DIAG] = {"Serviço e diagnóstico", "Service and diagnostics",
                          "Servicio y diagnóstico"},

    /* ----- limites de alarme ----- */
    [STR_LIMITS_TITLE] = {"Limites de alarme", "Alarm limits", "Límites de alarma"},
    [STR_LIMITS_WARN] = {"Valores sugeridos são ponto de partida - confirme com a equipe clínica.",
                         "Suggested values are a starting point - confirm with the clinical team.",
                         "Los valores sugeridos son un punto de partida - confirme con el equipo clínico."},
    [STR_MIN] = {"Mínimo", "Minimum", "Mínimo"},
    [STR_MAX] = {"Máximo", "Maximum", "Máximo"},
    [STR_LOAD_SUGGESTED] = {"Carregar sugeridos", "Load suggested",
                            "Cargar sugeridos"},

    /* ----- servico ----- */
    [STR_SERVICE_TITLE] = {"Serviço", "Service", "Servicio"},
    [STR_LINK]       = {"Enlace com os sensores", "Sensor link", "Enlace con los sensores"},
    [STR_LINK_STATE] = {"Estado", "State", "Estado"},
    [STR_LINK_UP]    = {"Conectado", "Connected", "Conectado"},
    [STR_LINK_DOWN]  = {"Sem comunicação", "No communication", "Sin comunicación"},
    [STR_FRAMES_RX]   = {"Quadros recebidos", "Frames received", "Tramas recibidas"},
    [STR_FRAMES_LOST] = {"Quadros perdidos", "Frames lost", "Tramas perdidas"},
    [STR_SINCE_LAST]  = {"Desde o último", "Since last", "Desde la última"},
    [STR_IDENT]     = {"Identificação", "Identification", "Identificación"},
    [STR_FIRMWARE]  = {"Firmware", "Firmware", "Firmware"},
    [STR_UPTIME]    = {"Tempo ligado", "Uptime", "Tiempo encendido"},
    [STR_LAST_CALIB] = {"Última calibração", "Last calibration", "Última calibración"},
    [STR_NO_RECORD] = {"sem registro", "no record", "sin registro"},
    /* Distingue "aparelho novo" de "aparelho que tinha calibracao e perdeu".
     * Os dois caem no mesmo estado — de fabrica, sem data — e so este texto
     * separa um do outro para quem esta na frente da tela de servico. */
    /* Curto porque divide a linha com o rotulo "ultima calibracao", que ja diz
     * do que se trata — a versao com "registro" na frente encostava no rotulo
     * em espanhol, onde "Ultima calibracion" e um caractere mais longa. */
    [STR_CAL_RECORD_LOST] = {"perdido - recalibre",
                             "lost - recalibrate",
                             "perdido - recalibre"},
    [STR_MAINT]     = {"Manutenção", "Maintenance", "Mantenimiento"},
    [STR_ALARM_AUDIBLE_Q] = {"Confirme que o alarme é audível.",
                             "Confirm the alarm is audible.",
                             "Confirme que la alarma es audible."},
    [STR_TEST_ALARM] = {"Testar alarme", "Test alarm", "Probar alarma"},
    [STR_PLAYING]    = {"Tocando...", "Playing...", "Sonando..."},
    [STR_HEARD_THREE] = {"Ouviu os três bipes?", "Did you hear three beeps?",
                         "¿Escuchó los tres pitidos?"},
    /* "Reiniciar contadores" e nao "Poner contadores a cero": o botao tem 192
     * px e a forma longa saia cortada, virando "ner contadores a ce". */
    [STR_RESET_COUNTERS] = {"Zerar contadores", "Reset counters",
                            "Reiniciar contadores"},
    [STR_FACTORY_RESET] = {"Restaurar padrão de fábrica", "Restore factory defaults",
                           "Restaurar valores de fábrica"},
    /* Diz tudo o que resetSettings() devolve a fabrica, e o que fica. Ate a
     * bancada 9 (24/11/2026) falava so dos limiares, e o brilho, o volume e o
     * idioma voltavam sem aviso. */
    [STR_FACTORY_CONFIRM] = {"Restaurar padrão de fábrica?\n\n"
                             "Limiares de alarme, brilho, volume, idioma e demais\n"
                             "ajustes voltam ao padrão. A calibração e os exames\n"
                             "gravados não são apagados.",
                             "Restore factory defaults?\n\n"
                             "Alarm limits, brightness, volume, language and other\n"
                             "settings return to default. The calibration and\n"
                             "recorded exams are not erased.",
                             "Restaurar valores de fábrica?\n\n"
                             "Límites de alarma, brillo, volumen, idioma y demás\n"
                             "ajustes vuelven al valor de fábrica. La calibración\n"
                             "y los exámenes no se borran."},
    [STR_RESTORE] = {"Restaurar", "Restore", "Restaurar"},

    /* ----- alarmes ----- */
    [STR_AL_FIO2_LOW]  = {"FiO2 baixa - verifique a fonte de O2",
                          "Low FiO2 - check the O2 supply",
                          "FiO2 baja - verifique la fuente de O2"},
    [STR_AL_FIO2_HIGH] = {"FiO2 alta - verifique a mistura",
                          "High FiO2 - check the gas mixture",
                          "FiO2 alta - verifique la mezcla"},
    [STR_AL_VO2_LOW]   = {"VO2 abaixo da faixa", "VO2 below range",
                          "VO2 por debajo del rango"},
    [STR_AL_VO2_HIGH]  = {"VO2 acima da faixa", "VO2 above range",
                          "VO2 por encima del rango"},
    [STR_AL_VCO2_LOW]  = {"VCO2 abaixo da faixa", "VCO2 below range",
                          "VCO2 por debajo del rango"},
    [STR_AL_VCO2_HIGH] = {"VCO2 acima da faixa", "VCO2 above range",
                          "VCO2 por encima del rango"},
    [STR_AL_REE_LOW]   = {"Gasto energético abaixo da faixa",
                          "Energy expenditure below range",
                          "Gasto energético por debajo del rango"},
    [STR_AL_REE_HIGH]  = {"Gasto energético acima da faixa",
                          "Energy expenditure above range",
                          "Gasto energético por encima del rango"},
    [STR_AL_RQ_LOW]    = {"RQ baixo - avalie jejum ou vazamento",
                          "Low RQ - consider fasting or leak",
                          "RQ bajo - evalúe ayuno o fuga"},
    [STR_AL_RQ_HIGH]   = {"RQ alto - avalie hiperalimentação",
                          "High RQ - consider overfeeding",
                          "RQ alto - evalúe sobrealimentación"},
    [STR_AL_FR_LOW]    = {"Frequência respiratória baixa", "Low respiratory rate",
                          "Frecuencia respiratoria baja"},
    [STR_AL_FR_HIGH]   = {"Frequência respiratória alta", "High respiratory rate",
                          "Frecuencia respiratoria alta"},
    [STR_AL_SENSOR_LINK] = {"Sem comunicação com os sensores - verifique o cabo",
                            "No communication with sensors - check the cable",
                            "Sin comunicación con los sensores - verifique el cable"},
    [STR_AL_SENSOR_FAIL] = {"Falha no sensor - exame não pode continuar",
                            "Sensor failure - exam cannot continue",
                            "Fallo del sensor - el examen no puede continuar"},
    [STR_AL_SIGNAL_BAD]  = {"Sinal comprometido - verifique as conexões",
                            "Signal compromised - check connections",
                            "Señal comprometida - verifique las conexiones"},
    [STR_AL_CALIB_EXPIRED] = {"Calibração vencida - recalibre antes do exame",
                              "Calibration expired - recalibrate before the exam",
                              "Calibración vencida - recalibre antes del examen"},
    /* Diz o que fazer, nao so que falhou: quem esta a beira do leito precisa
     * saber que os dados estao parando de ser gravados AGORA. */
    [STR_AL_STORAGE_FAIL] = {"Falha ao gravar - dados do exame estão sendo perdidos",
                             "Write failure - exam data is being lost",
                             "Fallo de grabación - se están perdiendo datos del examen"},
    /* Diz que o aparelho VOLTOU aos limites de fabrica, e nao apenas que algo
     * se perdeu: sem isso o operador nao tem como saber que o equipamento
     * continua alarmando, so que por outros numeros. */
    [STR_AL_LIMITS_LOST] = {"Limites de alarme perdidos - valores de fábrica em uso",
                            "Alarm limits lost - factory values in use",
                            "Límites de alarma perdidos - valores de fábrica en uso"},
    /* Limites, ajustes ou calibracao que nao gravaram (R16-13, 16/10/2026). O
     * que esta em uso continua valendo; o que se perde e no proximo arranque,
     * e e isso que a frase diz. */
    [STR_AL_CONFIG_SAVE] = {"Ajustes não gravados - valem até desligar",
                            "Settings not saved - valid until power-off",
                            "Ajustes no guardados - valen hasta apagar"},
    /* Relogio sem hora valida (R16-11, decisao D-15 de 16/10/2026): o que o
     * operador tem de fazer, e nao so o que aconteceu. */
    [STR_AL_CLOCK_UNSET] = {"Relógio sem hora - acerte data e hora",
                            "Clock not set - set date and time",
                            "Reloj sin hora - ajuste fecha y hora"},
    [STR_REC_FAIL] = {"Não foi possível iniciar a gravação",
                      "Could not start recording",
                      "No se pudo iniciar la grabación"},
    [STR_SAVE_FAIL] = {"Falha ao salvar - não saia desta tela",
                       "Save failed - do not leave this screen",
                       "Fallo al guardar - no salga de esta pantalla"},
    [STR_DELETE]     = {"Apagar", "Delete", "Borrar"},
    [STR_DELETE_ASK] = {"Apagar este exame?", "Delete this exam?",
                        "¿Borrar este examen?"},
    /* Diz que e irreversivel ANTES, nao depois. Nao ha lixeira nem desfazer:
     * o arquivo sai da memoria e o exame do paciente vai junto.
     *
     * Em DUAS frases desde 21/09/2026, porque o desenho do William poe a
     * primeira em destaque na faixa ambar e a segunda em letra menor embaixo. */
    [STR_DELETE_WARN] = {"Esta ação não pode ser desfeita.",
                         "This action cannot be undone.",
                         "Esta acción no se puede deshacer."},
    [STR_DELETE_WARN_SUB] = {"O exame será apagado permanentemente da memória do aparelho.",
                             "The exam will be permanently erased from the device memory.",
                             "El examen se borrará de forma permanente de la memoria del equipo."},
    /* "Apagar exame" e nao so "Apagar": no dialogo o botao e o fim de uma
     * pergunta, e o verbo sozinho deixa o objeto para quem leu o titulo. */
    [STR_DELETE_EXAM]  = {"Apagar exame", "Delete exam", "Borrar examen"},
    [STR_DEL_WHEN]     = {"Data e hora", "Date and time", "Fecha y hora"},
    [STR_DEL_DURATION] = {"Duração", "Duration", "Duración"},
    [STR_DELETED]     = {"Exame apagado", "Exam deleted", "Examen borrado"},
    [STR_DELETE_FAIL] = {"Falha ao apagar - o exame continua na memória",
                         "Delete failed - the exam is still in memory",
                         "Fallo al borrar - el examen sigue en la memoria"},
    [STR_DELETE_BUSY] = {"Exame em gravação - finalize ou aborte antes",
                         "Exam is recording - finish or abort it first",
                         "Examen en grabación - finalice o aborte antes"},
    /* Usado em "1-32 de 76". Palavra solta, mas so ela varia entre idiomas: os
     * numeros sao montados com lv_snprintf. */
    [STR_OF] = {"de", "of", "de"},
    [STR_ENERGY_ACC] = {"Energia acumulada", "Cumulative energy",
                        "Energía acumulada"},
    /* Nao e limite de alarme: e a fronteira acima da qual a calorimetria
     * indireta perde confiabilidade, porque a transformacao de Haldane
     * amplifica o erro quando a fracao de O2 e alta. */
    [STR_FIO2_LIMIT] = {"limite de confiabilidade", "reliability limit",
                        "límite de fiabilidad"},
    [STR_ACCUMULATED] = {"acumulado no exame", "accumulated in the exam",
                         "acumulado en el examen"},

    /* ----- calibracao dos analisadores -----
     *
     * As notas dizem o que o fator SIGNIFICA, nao o que ele se chama: o nome
     * tecnico ("O2 Gain") fica em ingles na tela, igual ao do equipamento de
     * referencia, para o tecnico comparar numero com numero. O que precisa ser
     * entendido e a nota. */
    [STR_CALF_WARMUP]    = {"tempo desde o arranque na última calibração",
                            "time since power on at last calibration",
                            "tiempo desde el arranque en la última calibración"},
    [STR_CALF_AMB_PRESS] = {"pressão ambiente na calibração",
                            "ambient pressure during calibration",
                            "presión ambiente en la calibración"},
    [STR_CALF_ANA_PRESS] = {"pressão nos analisadores na calibração",
                            "analyzer pressure during calibration",
                            "presión en los analizadores en la calibración"},
    [STR_CALF_O2_TRIM]   = {"span de hardware do O2", "O2 hardware span",
                            "span de hardware del O2"},
    [STR_CALF_O2_GAIN]   = {"span de software do O2", "O2 software span",
                            "span de software del O2"},
    [STR_CALF_O2_BASE_SPONT] = {"linha de base do O2, modo espontâneo",
                                "O2 baseline, spontaneous mode",
                                "línea de base del O2, modo espontáneo"},
    [STR_CALF_O2_BASE_VENT]  = {"linha de base do O2, modo ventilador",
                                "O2 baseline, ventilator mode",
                                "línea de base del O2, modo ventilador"},
    [STR_CALF_CO2_TRIM]  = {"fator de hardware do CO2", "CO2 hardware factor",
                            "factor de hardware del CO2"},
    [STR_CALF_CO2_GAIN]  = {"span de software do CO2 (faixa vale ao nível do mar)",
                            "CO2 software span (range is at sea level)",
                            "span de software del CO2 (rango al nivel del mar)"},
    [STR_CALF_CO2_BASE]  = {"linha de base do CO2", "CO2 baseline",
                            "línea de base del CO2"},
    [STR_CALF_FIO2]      = {"O2 do ar ambiente na última calibração",
                            "ambient O2 at last calibration",
                            "O2 del aire ambiente en la última calibración"},
    [STR_CALF_FICO2]     = {"CO2 do ar ambiente na última calibração",
                            "ambient CO2 at last calibration",
                            "CO2 del aire ambiente en la última calibración"},

    [STR_CAL_TITLE]  = {"Calibração dos analisadores", "Analyzer calibration",
                        "Calibración de los analizadores"},
    [STR_CAL_BTN]    = {"Calibração", "Calibration", "Calibración"},
    [STR_CAL_NEVER]  = {"nunca calibrado", "never calibrated", "nunca calibrado"},
    [STR_CAL_LAST]   = {"última calibração", "last calibration",
                        "última calibración"},
    [STR_CAL_PASS]   = {"todos os fatores na faixa", "all factors within range",
                        "todos los factores en rango"},
    /* Diz QUANTOS, nao so que falhou: um fator fora e outra conversa de dez. */
    [STR_CAL_OUT_OF_RANGE] = {"fora da faixa", "out of range", "fuera de rango"},
    [STR_CAL_RANGE]  = {"faixa", "range", "rango"},
    [STR_CAL_DEFAULTS] = {"Restaurar padrões", "Restore defaults",
                          "Restaurar valores"},
    [STR_CAL_DEFAULTS_CONFIRM] = {"Restaurar os padrões?\n\n"
                                  "A calibração é apagada: fatores, data e referências.\n"
                                  "Só um técnico com cilindro de gás a refaz.",
                                  "Restore defaults?\n\n"
                                  "The calibration is erased: factors, date and references.\n"
                                  "Only a technician with a gas cylinder can redo it.",
                                  "¿Restaurar los valores?\n\n"
                                  "Se borra la calibración: factores, fecha y referencias.\n"
                                  "Solo un técnico con cilindro de gas la rehace."},
    [STR_CAL_REFS]   = {"Gás de referência do cilindro", "Cylinder reference gas",
                        "Gas de referencia del cilindro"},
    /* Por que digitar em vez de assumir a mistura nominal. */
    [STR_CAL_REF_HINT] = {"Use os valores do certificado do cilindro, não os "
                          "nominais: o erro do lote entra em toda medida.",
                          "Use the values from the cylinder certificate, not the "
                          "nominal ones: the batch error enters every measurement.",
                          "Use los valores del certificado del cilindro, no los "
                          "nominales: el error del lote entra en cada medida."},
    [STR_CAL_GAS_O2]  = {"O2 de referência", "O2 reference", "O2 de referencia"},
    [STR_CAL_GAS_CO2] = {"CO2 de referência", "CO2 reference", "CO2 de referencia"},
    [STR_CAL_WARMUP_HINT] = {"Calibrar com gás exige 20 min de aquecimento.",
                             "Gas calibration requires 20 min of warm-up.",
                             "La calibración con gas exige 20 min de calentamiento."},

    /* ----- calibracao pre-exame -----
     *
     * STR_TEST_MODE, STR_MODE_HINT e STR_START_TEST nao entram aqui: ja
     * existiam mais acima nesta tabela e ninguem os usava, exatamente como
     * as mensagens de alarme. O que faltava era a tela chama-los. */
    [STR_SEARCH_PATIENT] = {"Buscar paciente", "Search patient",
                            "Buscar paciente"},
    [STR_FILTER_BY_NAME] = {"Filtrar por nome", "Filter by name",
                            "Filtrar por nombre"},
    [STR_NO_PATIENTS] = {"Nenhum paciente no arquivo",
                         "No patients in the archive",
                         "Ningún paciente en el archivo"},
    [STR_NO_PATIENT_MATCH] = {"Nenhum paciente com esse nome",
                              "No patient with that name",
                              "Ningún paciente con ese nombre"},
    [STR_EXAMS_SHORT] = {"exames", "exams", "exámenes"},
    [STR_EXAM_SHORT_ONE] = {"exame", "exam", "examen"},
    [STR_RESULT_TITLE] = {"Resultado do exame", "Exam result",
                          "Resultado del examen"},
    /* Sem o numero: ele vem do ajuste "Intervalo de media" e e concatenado por
     * quem desenha, com STR_MIN_SHORT. O especificador de formato fica no
     * CODIGO e nao na tabela — tradutor nao tem como quebrar o que nao ve, e
     * "%u" errado numa traducao seria falha em tempo de execucao.
     *
     * O nome mudou de STR_BEST_5MIN para STR_BEST_WINDOW de proposito: assim o
     * compilador aponta qualquer lugar que tenha ficado com o 5 embutido. */
    [STR_BEST_WINDOW] = {"Melhores", "Best", "Mejores"},
    [STR_WINDOW_START] = {"Início", "Start", "Inicio"},
    [STR_WINDOW_END]   = {"Fim", "End", "Fin"},
    [STR_SAMPLES]      = {"amostras", "samples", "muestras"},
    /* Amostra suspeita e a que foi gravada com o sinal comprometido. Media que
     * inclui uma delas nao vira laudo sem alguem olhar. */
    [STR_SUSPECT_SAMPLES] = {"suspeitas", "suspect", "sospechosas"},
    [STR_STEADY_YES] = {"estável", "steady", "estable"},
    [STR_STEADY_NO]  = {"instável", "unsteady", "inestable"},
    /* Trecho com menos de 5 min de amostras validas (R16-09, decisao D-11 de
     * 16/10/2026): nem estavel nem instavel, a regra da monitoracao. A frase da
     * decisao era "trecho curto para dizer", e com "CV 10,0% / 10,0%" na frente
     * ela passava 23 px da margem em portugues e em espanhol (medido). */
    [STR_STEADY_SHORT] = {"trecho curto", "too short", "tramo corto"},
    [STR_EXAM_TOO_SHORT] = {"Exame curto demais para",
                            "Exam too short for",
                            "Examen demasiado corto para"},
    /* O exame tem o tamanho, mas todo trecho dele esta suspeito (R16-12,
     * 16/10/2026): ate aqui saia o "curto demais" acima, que nao era verdade. */
    [STR_NO_VALID_WINDOW] = {"Nenhum trecho válido de",
                             "No valid stretch of",
                             "Ningún tramo válido de"},
    [STR_GO_TO_EXAMS] = {"Ir para exames", "Go to exams", "Ir a exámenes"},
    [STR_OPEN] = {"Abrir", "Open", "Abrir"},
    [STR_LICENSES] = {"Licenças de código aberto", "Open source licenses",
                      "Licencias de código abierto"},
    /* A frase de abertura da tela de licencas. E texto NOSSO, nao das
     * licencas: por isso traduz, enquanto o corpo abaixo dela fica na forma
     * original. Antes ela era bilingue a mao, portugues e ingles na mesma
     * string separados por barra, o que atendia dois idiomas e ignorava o
     * espanhol. */
    /* Rotulo do BOTAO que abre as licencas, separado do titulo da tela.
     * Eram a mesma string, e ela tem de servir a dois espacos muito
     * diferentes: um titulo largo e um botao de 196 px entre outros dois. Em
     * espanhol "Licencias de codigo abierto" nao cabia no botao e saia
     * cortada. Titulo continua completo; botao fica curto, e a tela de destino
     * diz o resto. */
    [STR_LIC_BTN] = {"Licenças", "Licenses", "Licencias"},
    [STR_LIC_INTRO] = {"Este equipamento contém software de terceiros, "
                       "distribuído sob as licenças abaixo.",
                       "This device contains third-party software distributed "
                       "under the following licenses.",
                       "Este equipo contiene software de terceros, distribuido "
                       "bajo las licencias siguientes."},
    [STR_PRED_EQ] = {"Equação de predito", "Predicted equation",
                     "Ecuación de predicho"},
    /* Diz que a escolha muda o alvo, nao so o numero exibido. */
    /* Uma linha: a coluna esquerda desta tela nao tem altura para duas. O que
     * ficou de fora — equacoes diferentes exigem dados diferentes do paciente —
     * o proprio aparelho ja diz, ao mostrar "predito indisponivel" quando falta
     * campo. */
    [STR_PRED_HINT] = {"Muda a referência do '% do predito'.",
                       "Changes the reference for '% of predicted'.",
                       "Cambia la referencia del '% de lo predicho'."},
    [STR_CAL_SENSORS_NOTE] = {"O teste só pode começar com os três sensores aprovados.",
                              "The test can only start with all three sensors passed.",
                              "La prueba solo puede empezar con los tres sensores aprobados."},

    /* ----- ajustes gerais -----
     *
     * Vieram da tabela langGeneral[] que morava dentro de general.c, com um
     * TR() proprio. Duas tabelas para o mesmo fim significavam que acrescentar
     * idioma exigia lembrar das duas, e a segunda so existia por ser herdada do
     * capnografo. */
    [STR_GEN_TITLE] = {"Geral", "General", "General"},
    [STR_GEN_LANG_OPTS] = {"Português\nInglês\nEspanhol",
                           "Portuguese\nEnglish\nSpanish",
                           "Portugués\nInglés\nEspañol"},
    [STR_GEN_LANG]    = {"Idioma", "Language", "Idioma"},
    [STR_GEN_HOURFMT_OPTS] = {"12 horas\n24 horas", "12-hour\n24-hour",
                              "12 horas\n24 horas"},
    [STR_GEN_HOURFMT] = {"Formato de hora:", "Time format:", "Formato de hora:"},

    [STR_GEN_THEME] = {"Tema da tela:", "Screen theme:", "Tema de pantalla:"},
    /* A ORDEM DAS TRES OPCOES E CONTRATO: o indice escolhido vira themeId_t
     * direto, na mesma ordem do THEME_LIST em mdiTheme.h. Trocar de lugar aqui
     * sem trocar la faz o operador escolher um tema e receber outro.
     *
     * PEN-120: acentos conferidos na fonte. O dropdown usa lv_font_tt_20 e a
     * dica lv_font_tt_16, as duas sobre o System_Font[] do tt_font.c, que cobre
     * U+00E0..U+00FC (o o agudo e U+00F3); o mesmo arquivo ja usa "llegó" e
     * "medición". Ingles nao leva acento. */
    [STR_GEN_THEME_OPTS] = {"Ardósia\nClaro\nAlto contraste",
                            "Slate\nLight\nHigh contrast",
                            "Pizarra\nClaro\nAlto contraste"},
    [STR_GEN_THEME_HINT] = {"Vale no próximo arranque do aparelho.",
                            "Takes effect on the next start-up.",
                            "Se aplica en el próximo arranque."},
    [STR_GEN_DATEFMT] = {"Formato de data:", "Date format:", "Formato de fecha:"},
    /* A ORDEM DAS TRES OPCOES E CONTRATO, nao gosto: o indice escolhido indexa
     * dateFormat[] em app.cpp (%d-%m-%Y, %Y-%m-%d, %Y-%d-%m, nesta ordem).
     * Trocar a ordem aqui, em qualquer idioma, faz o aparelho exibir a data no
     * formato errado. Acrescentar opcao exige mexer nos dois lugares.
     *
     * Muda so o mnemonico do ano: "aaaa" em portugues e espanhol (ano/ano),
     * "yyyy" em ingles (year). */
    [STR_GEN_DATEFMT_OPTS] = {"dd/mm/aaaa\naaaa/mm/dd\naaaa/dd/mm",
                              "dd/mm/yyyy\nyyyy/mm/dd\nyyyy/dd/mm",
                              "dd/mm/aaaa\naaaa/mm/dd\naaaa/dd/mm"},
    [STR_GEN_HOUR]    = {"Hora", "Hour", "Hora"},
    [STR_GEN_MIN]     = {"Minuto", "Minute", "Minuto"},
    [STR_GEN_SEC]     = {"Segundo", "Second", "Segundo"},
    [STR_GEN_DAY]     = {"Dia", "Day", "Día"},
    [STR_GEN_MONTH]   = {"Mês", "Month", "Mes"},
    [STR_GEN_YEAR]    = {"Ano", "Year", "Año"},
    [STR_GEN_MONTHS]  = {"Janeiro\nFevereiro\nMarço\nAbril\nMaio\nJunho\n"
                         "Julho\nAgosto\nSetembro\nOutubro\nNovembro\nDezembro",
                         "January\nFebruary\nMarch\nApril\nMay\nJune\n"
                         "July\nAugust\nSeptember\nOctober\nNovember\nDecember",
                         "Enero\nFebrero\nMarzo\nAbril\nMayo\nJunio\n"
                         "Julio\nAgosto\nSeptiembre\nOctubre\nNoviembre\nDiciembre"},
};

const char * TXT(strId_t id)
{
    if(id >= STR_COUNT) return "?";

    const char * s = str[id][IDIOM];
    /* Coluna vazia cai no portugues em vez de sumir da tela. Um rotulo em
     * branco parece defeito de desenho; texto no idioma errado pelo menos se
     * le e denuncia o que falta traduzir. */
    return (s && s[0]) ? s : str[id][PORTUGUESE];
}

const char * txtExams(uint32_t n)
{
    /* Singular so com um. Zero fica no plural nos tres idiomas ("0 exames",
     * "0 exams", "0 examenes"). */
    return TXT(n == 1u ? STR_EXAM_SHORT_ONE : STR_EXAMS_SHORT);
}

void i18nRetranslateAll(void)
{
    calHomeTranslateWidgets();
    calorimeterTranslateWidgets();
    calSettingsTranslateWidgets();
    calAlarmsTranslateWidgets();
    calServiceTranslateWidgets();
    calCalibTranslateWidgets();
    calLicensesTranslateWidgets();
    calResultsTranslateWidgets();
    calPatientsTranslateWidgets();
    calChartsTranslateWidgets();
    examListTranslateWidgets();
    testFlowTranslateWidgets();
    /* Estava de fora: era a unica tela com tabela propria, e por isso a
     * unica que se retraduzia sozinha. */
    generalTranslateWidgets();
}
