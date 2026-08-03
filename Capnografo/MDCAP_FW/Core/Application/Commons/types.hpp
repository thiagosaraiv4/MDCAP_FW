/**
 * @file com_return_enum.h
 * @author Samuel Almeida Rocha (samuel.almeida@fieb.org.br)
 * @brief Common types for all projects
 * @version 0.1
 * @date 2023-10-26
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef APPLICATION_COMMONS_TYPES_HPP_
#define APPLICATION_COMMONS_TYPES_HPP_

typedef enum
{
    /*************************** INFORMATION TYPE RETURN LIST *******************************************/
    /* 						NAME --------------------------- VALUE ---- DESCRIPTION                     */
    ANSWERED_REQUEST        = 0x0000, /* Usual answer. Conclusion.     								    */
    OPERATION_IDLE                  , /* No specific operation is running.                              */
    OPERATION_RUNNING               , /* Routine is busy with its task or with the caller-related task. */
    FUNCTION_BUSY                   , /* Routine is busy with a task related with another caller.       */

    /******** TYPE DELIMITER ITEM *************************************************/
    RETURN_ERROR_VALUE              , /* From this value onwards the answer is of error type.           */

    /******* ERROR TYPE RETURN LIST ***********************************************/
    ERR_UNKNOWN                     , /* Unknown error */
    ERR_SPEED           			, /* This device does not work in the active speed mode.            */
    ERR_RANGE           			, /* Parameter out of range.                                        */
    ERR_VALUE           			, /* Parameter of incorrect value.                                  */
    ERR_OVERFLOW        			, /* Timer overflow.                                                */
    ERR_MATH            			, /* Mathematical error.                                            */
    ERR_ENABLED         			, /* Device is enabled.                                             */
    ERR_DISABLED        			, /* Device is disabled.                                            */
    ERR_BUSY            			, /* Device is busy.                                                */
    ERR_NOTAVAIL        			, /* Requested value or method not available.                       */
    ERR_RXEMPTY         			, /* No data in receiver.                                           */
    ERR_TXFULL          			, /* Transmitter is full.                                           */
    ERR_BUSOFF          			, /* Bus not available.                                             */
    ERR_OVERRUN         			, /* Overrun error is detected.                                     */
    ERR_FRAMING         			, /* Framing error is detected.                                     */
    ERR_PARITY          			, /* Parity error is detected.                                      */
    ERR_NOISE           			, /* Noise error is detected.                                       */
    ERR_IDLE            			, /* Idle error is detected.                                        */
    ERR_FAULT           			, /* Fault error is detected.                                       */
    ERR_BREAK           			, /* Break char is received during communication.                   */
    ERR_CRC             			, /* CRC error is detected.                                         */
    ERR_ARBITR          			, /* A node losts arbitration (communication conflict).             */
    ERR_PROTECT         			, /* Protection error is detected.                                  */
    ERR_UNDERFLOW       			, /* Underflow error is detected.                                   */
    ERR_UNDERRUN        			, /* Underrun error is detected.                                    */
    ERR_COMMON          			, /* Common error of a device.                                      */
    ERR_LINSYNC         			, /* LIN synchronization error is detected.                         */
    ERR_FAILED          			, /* Requested functionality or process failed.                     */
    ERR_QFULL           			, /* Queue is full.                                                 */
    ERR_QEMPTY           			, /* Queue is empty.                                                 */
    ERR_PARAM_MASK      			, /* Invalid mask.                                                  */
    ERR_PARAM_MODE      			, /* Invalid mode.                                                  */
    ERR_PARAM_INDEX     			, /* Invalid index.                                                 */
    ERR_PARAM_DATA      			, /* Invalid data.                                                  */
    ERR_PARAM_SIZE      			, /* Invalid size.                                                  */
    ERR_PARAM_VALUE     			, /* Invalid value.                                                 */
    ERR_PARAM_RANGE     			, /* Invalid parameter's range or parameters' combination.          */
    ERR_PARAM_LOW_VALUE 			, /* Invalid value (LOW part).                                      */
    ERR_PARAM_HIGH_VALUE			, /* Invalid value (HIGH part).                                     */
    ERR_PARAM_ADDRESS   			, /* Invalid address.                                               */
    ERR_PARAM_PARITY    			, /* Invalid parity.                                                */
    ERR_PARAM_WIDTH     			, /* Invalid width.                                                 */
    ERR_PARAM_LENGTH    			, /* Invalid length.                                                */
    ERR_PARAM_ADDRESS_TY			, /* Invalid address type.                                          */
    ERR_PARAM_COMMAND_TY			, /* Invalid command type.                                          */
    ERR_PARAM_COMMAND   			, /* Invalid command.                                               */
    ERR_PARAM_RECIPIENT 			, /* Invalid recipient.                                             */
    ERR_PARAM_BUFFER_COU			, /* Invalid buffer count.                                          */
    ERR_PARAM_ID        			, /* Invalid ID.                                                    */
    ERR_PARAM_GROUP     			, /* Invalid group.                                                 */
    ERR_PARAM_CHIP_SELEC			, /* Invalid chip select.                                           */
    ERR_PARAM_ATTRIBUTE_			, /* Invalid set of attributes.                                     */
    ERR_PARAM_SAMPLE_COU			, /* Invalid sample count.                                          */
    ERR_PARAM_CONDITION 			, /* Invalid condition.                                             */
    ERR_PARAM_TICKS     			, /* Invalid ticks parameter.                                       */
    ERR_PARAM_INIT      			, /* Invalid init parameter.                                        */
    ERR_PARAM_CONFIG    			, /* Invalid config parameter.                                      */
    ERR_DEVICE          			, /* Error with target device.                                      */
    ERR_NO_FILE         			, /* Could not find the file.                                       */
    ERR_FILE_EMPTY      			, /* File empty.                                                    */
    ERR_MEM_EMPTY       			, /* Memory empty.                                                  */
    ERR_TIMEOUT_REACHED       		, /* Timeout.                                                       */
    ERR_NOT_FOUND             		, /* Not found.                                                     */
    ERR_EXECUTION_FAILED      		, /* Execution failed												                        */

    UART_STATUS_BUS_NOT_OWNED,
}returnCode_t;


#endif /* APPLICATION_COMMONS_TYPES_HPP_ */
