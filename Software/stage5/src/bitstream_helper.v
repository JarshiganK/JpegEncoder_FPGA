module bitstream_helper (
    clk,
    reset,
    address,
    read,
    write,
    writedata,
    readdata
);

    input         clk;
    input         reset;
    input  [2:0]  address;
    input         read;
    input         write;
    input  [31:0] writedata;
    output [31:0] readdata;

    reg [31:0] readdata;

    reg [31:0] code_reg;
    reg [63:0] bitbuf;
    reg [6:0]  bitcount;
    reg [31:0] bytecount_reg;

    /* Deeper output FIFO */
    reg [7:0] out_fifo [0:127];
    reg [6:0] wr_ptr;
    reg [6:0] rd_ptr;
    reg [7:0] used;
    reg       overflow_reg;

    reg [63:0] tmp_buf;
    reg [6:0]  tmp_count;
    reg [6:0]  tmp_wr;
    reg [7:0]  tmp_used;
    reg [31:0] tmp_bytecount;
    reg [7:0]  tmp_outb;
    reg [31:0] code_masked;
    reg [63:0] keep_mask;
    reg [5:0]  nbits_local;
    reg        tmp_overflow;

    integer j;

    always @(posedge clk or posedge reset) begin
        if (reset) begin
            code_reg      <= 32'd0;
            bitbuf        <= 64'd0;
            bitcount      <= 7'd0;
            bytecount_reg <= 32'd0;
            wr_ptr        <= 7'd0;
            rd_ptr        <= 7'd0;
            used          <= 8'd0;
            overflow_reg  <= 1'b0;
            readdata      <= 32'd0;
        end else begin
            if (write) begin
                case (address)

                    /* CTRL
                     * bit0 = INIT
                     * bit1 = FLUSH
                     */
                    3'd0: begin
                        if (writedata[0]) begin
                            code_reg      <= 32'd0;
                            bitbuf        <= 64'd0;
                            bitcount      <= 7'd0;
                            bytecount_reg <= 32'd0;
                            wr_ptr        <= 7'd0;
                            rd_ptr        <= 7'd0;
                            used          <= 8'd0;
                            overflow_reg  <= 1'b0;
                        end else if (writedata[1]) begin
                            tmp_buf       = bitbuf;
                            tmp_count     = bitcount;
                            tmp_wr        = wr_ptr;
                            tmp_used      = used;
                            tmp_bytecount = bytecount_reg;
                            tmp_overflow  = overflow_reg;

                            if (tmp_count != 0) begin
                                if (tmp_used < 8'd128) begin
                                    /* Left-align remaining bits into one byte */
                                    tmp_outb = (tmp_buf << (8 - tmp_count)) & 8'hFF;

                                    out_fifo[tmp_wr] <= tmp_outb;
                                    tmp_wr        = tmp_wr + 7'd1;
                                    tmp_used      = tmp_used + 8'd1;
                                    tmp_bytecount = tmp_bytecount + 32'd1;

                                    if (tmp_outb == 8'hFF) begin
                                        if (tmp_used < 8'd128) begin
                                            out_fifo[tmp_wr] <= 8'h00;
                                            tmp_wr        = tmp_wr + 7'd1;
                                            tmp_used      = tmp_used + 8'd1;
                                            tmp_bytecount = tmp_bytecount + 32'd1;
                                        end else begin
                                            tmp_overflow = 1'b1;
                                        end
                                    end
                                end else begin
                                    tmp_overflow = 1'b1;
                                end
                            end

                            bitbuf        <= 64'd0;
                            bitcount      <= 7'd0;
                            wr_ptr        <= tmp_wr;
                            used          <= tmp_used;
                            bytecount_reg <= tmp_bytecount;
                            overflow_reg  <= tmp_overflow;
                        end
                    end

                    /* CODE */
                    3'd1: begin
                        code_reg <= writedata;
                    end

                    /* NBITS: writing here performs PUTBITS */
                    3'd2: begin
                        nbits_local = writedata[5:0];

                        tmp_buf       = bitbuf;
                        tmp_count     = bitcount;
                        tmp_wr        = wr_ptr;
                        tmp_used      = used;
                        tmp_bytecount = bytecount_reg;
                        tmp_overflow  = overflow_reg;

                        if (nbits_local != 0) begin
                            if (nbits_local >= 6'd32)
                                code_masked = code_reg;
                            else
                                code_masked = code_reg & ((32'h1 << nbits_local) - 1);

                            /* Append new bits at the low end */
                            tmp_buf   = (tmp_buf << nbits_local) | code_masked;
                            tmp_count = tmp_count + nbits_local;

                            /* Emit as many full bytes as possible */
                            for (j = 0; j < 8; j = j + 1) begin
                                if (tmp_count >= 8) begin
                                    if (tmp_used < 8'd128) begin
                                        tmp_outb = (tmp_buf >> (tmp_count - 8)) & 8'hFF;

                                        out_fifo[tmp_wr] <= tmp_outb;
                                        tmp_wr        = tmp_wr + 7'd1;
                                        tmp_used      = tmp_used + 8'd1;
                                        tmp_bytecount = tmp_bytecount + 32'd1;
                                        tmp_count     = tmp_count - 8;

                                        /* Keep only remaining valid bits */
                                        if (tmp_count == 0)
                                            tmp_buf = 64'd0;
                                        else begin
                                            keep_mask = (64'h1 << tmp_count) - 1;
                                            tmp_buf = tmp_buf & keep_mask;
                                        end

                                        if (tmp_outb == 8'hFF) begin
                                            if (tmp_used < 8'd128) begin
                                                out_fifo[tmp_wr] <= 8'h00;
                                                tmp_wr        = tmp_wr + 7'd1;
                                                tmp_used      = tmp_used + 8'd1;
                                                tmp_bytecount = tmp_bytecount + 32'd1;
                                            end else begin
                                                tmp_overflow = 1'b1;
                                            end
                                        end
                                    end else begin
                                        tmp_overflow = 1'b1;
                                    end
                                end
                            end

                            bitbuf        <= tmp_buf;
                            bitcount      <= tmp_count;
                            wr_ptr        <= tmp_wr;
                            used          <= tmp_used;
                            bytecount_reg <= tmp_bytecount;
                            overflow_reg  <= tmp_overflow;
                        end
                    end

                    default: begin
                    end
                endcase
            end

            if (read) begin
                case (address)
                    /* STATUS
                     * bit11 = overflow
                     * bit10 = empty
                     * bit9  = full
                     * low 8 bits = queued byte count
                     */
                    3'd3: begin
                        readdata <= {20'd0, overflow_reg, (used == 8'd0), (used == 8'd128), 1'b0, used};
                    end

                    /* OUTBYTE: pops one byte */
                    3'd4: begin
                        if (used != 0) begin
                            readdata <= {24'd0, out_fifo[rd_ptr]};
                            rd_ptr   <= rd_ptr + 7'd1;
                            used     <= used - 8'd1;
                        end else begin
                            readdata <= 32'd0;
                        end
                    end

                    /* BYTECOUNT */
                    3'd5: begin
                        readdata <= bytecount_reg;
                    end

                    default: begin
                        readdata <= 32'd0;
                    end
                endcase
            end
        end
    end

endmodule