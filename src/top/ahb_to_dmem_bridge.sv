`include "scr1_memif.svh"

module ahb_to_dmem_bridge (
    input  logic        clk,
    input  logic        rst_n,

    input  logic        hsel,
    input  logic [31:0] haddr,
    input  logic [1:0]  htrans,
    input  logic        hwrite,
    input  logic [2:0]  hsize,
    input  logic [31:0] hwdata,
    input  logic        hready_in,
    output logic [31:0] hrdata,
    output logic        hready_out,
    output logic        hresp,

    output logic                    dmem_req,
    output type_scr1_mem_cmd_e      dmem_cmd,
    output type_scr1_mem_width_e    dmem_width,
    output logic [31:0]             dmem_addr,
    output logic [31:0]             dmem_wdata,
    input  logic                    dmem_req_ack,
    input  logic [31:0]             dmem_rdata,
    input  type_scr1_mem_resp_e     dmem_resp
);

    typedef enum logic [1:0] {
        IDLE,
        REQ,
        WAIT_RESP
    } state_t;

    state_t state;

    logic        addr_phase_write;
    logic [31:0] addr_phase_addr;
    logic [1:0]  addr_phase_width;

    logic ahb_valid_trans;
    assign ahb_valid_trans = hsel && hready_in && htrans[1];

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            state            <= IDLE;
            addr_phase_write <= 1'b0;
            addr_phase_addr  <= 32'd0;
            addr_phase_width <= 2'b10;
        end else begin
            case (state)
                IDLE: begin
                    if (ahb_valid_trans) begin
                        state            <= REQ;
                        addr_phase_write <= hwrite;
                        addr_phase_addr  <= haddr;
                        addr_phase_width <= hsize[1:0];
                    end
                end

                REQ: begin
                    if (dmem_req_ack) begin
                        state <= WAIT_RESP;
                    end
                end

                WAIT_RESP: begin
                    if (dmem_resp != SCR1_MEM_RESP_NOTRDY) begin
                        if (ahb_valid_trans) begin
                            state            <= REQ;
                            addr_phase_write <= hwrite;
                            addr_phase_addr  <= haddr;
                            addr_phase_width <= hsize[1:0];
                        end else begin
                            state <= IDLE;
                        end
                    end
                end

                default: state <= IDLE;
            endcase
        end
    end


    assign dmem_req   = (state == REQ);
    assign dmem_cmd   = addr_phase_write ? SCR1_MEM_CMD_WR : SCR1_MEM_CMD_RD;
    assign dmem_width = type_scr1_mem_width_e'(addr_phase_width);

    assign dmem_addr  = addr_phase_addr;
    assign dmem_wdata = hwdata;

    assign hrdata     = dmem_rdata;
    assign hresp      = (dmem_resp == SCR1_MEM_RESP_RDY_ER);
    assign hready_out = (state == IDLE) || ((state == WAIT_RESP) && (dmem_resp != SCR1_MEM_RESP_NOTRDY));

endmodule
