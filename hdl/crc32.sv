module crc32 (
    input  logic        clk,
    input  logic        rst_n,
    input  logic        start,
    input  logic [31:0] data_in,
    output logic [31:0] data_out,
    output logic        done
);

    logic [31:0] crc_reg;

    // Standard CRC-32 (Ethernet) polynomial: 0x04C11DB7
    function automatic [31:0] crc32_step(input [31:0] crc, input [7:0] byte_in);
        logic [31:0] c;
        integer i;
        begin
            c = crc ^ {24'b0, byte_in};
            for (i = 0; i < 8; i = i + 1) begin
                if (c[0])
                    c = (c >> 1) ^ 32'hEDB88320;
                else
                    c = c >> 1;
            end
            crc32_step = c;
        end
    endfunction

    typedef enum logic [2:0] {IDLE, BYTE0, BYTE1, BYTE2, BYTE3, DONE} state_t;
    state_t state;

    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            state    <= IDLE;
            crc_reg  <= 32'hFFFFFFFF;
            done     <= 1'b0;
            data_out <= 32'b0;
        end else begin
            case (state)
                IDLE: begin
                    done <= 1'b0;
                    if (start) begin
                        crc_reg <= 32'hFFFFFFFF;
                        state   <= BYTE0;
                    end
                end
                BYTE0: begin
                    crc_reg <= crc32_step(crc_reg, data_in[7:0]);
                    state   <= BYTE1;
                end
                BYTE1: begin
                    crc_reg <= crc32_step(crc_reg, data_in[15:8]);
                    state   <= BYTE2;
                end
                BYTE2: begin
                    crc_reg <= crc32_step(crc_reg, data_in[23:16]);
                    state   <= BYTE3;
                end
                BYTE3: begin
                    crc_reg <= crc32_step(crc_reg, data_in[31:24]);
                    state   <= DONE;
                end
                DONE: begin
                    data_out <= crc_reg ^ 32'hFFFFFFFF;
                    done     <= 1'b1;
                    state    <= IDLE;
                end
                default: state <= IDLE;
            endcase
        end
    end

endmodule
