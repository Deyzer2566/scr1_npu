`include "scr1_arch_description.svh"
`include "scr1_memif.svh"

module npu_ahb_converter (
    // Common
    input   logic                                   rst_n,
    input   logic                                   clk,
    input   logic                                   rtc_clk,

    // Memory interface
    input   logic                                   dmem_req,
    input   type_scr1_mem_cmd_e                     dmem_cmd,
    input   type_scr1_mem_width_e                   dmem_width,
    input   logic [`SCR1_DMEM_AWIDTH-1:0]           dmem_addr,
    input   logic [`SCR1_DMEM_DWIDTH-1:0]           dmem_wdata,
    output  logic                                   dmem_req_ack,
    output  logic [`SCR1_DMEM_DWIDTH-1:0]           dmem_rdata,
    output  type_scr1_mem_resp_e                    dmem_resp
);

memory_bus mbus();
npu #(.PE_COUNT(2)) n(.rst_i(~rst_n), .clk_i(clk), .bus(mbus));

//-------------------------------------------------------------------------------
// Local parameters declaration
//-------------------------------------------------------------------------------
localparam int unsigned NPU_ADDR_WIDTH = 5'd20;

logic                                               dmem_req_valid;

//-------------------------------------------------------------------------------
// Memory interface
//-------------------------------------------------------------------------------
assign dmem_req_valid   =   (dmem_width == SCR1_MEM_WIDTH_WORD) & (~|dmem_addr[1:0]);

assign dmem_req_ack     = 1'b1;

assign mbus.addr = dmem_addr[NPU_ADDR_WIDTH-2:0] + (dmem_addr[NPU_ADDR_WIDTH-1] == 1 ? 32'he0000000:0);
assign mbus.wdata = dmem_wdata;
assign mbus.we = (dmem_req && dmem_req_valid && dmem_cmd == SCR1_MEM_CMD_WR);
assign dmem_rdata = mbus.rdata;

always_ff @(negedge rst_n, posedge clk) begin
    if (~rst_n) begin
        dmem_resp   <= SCR1_MEM_RESP_NOTRDY;
        //dmem_rdata  <= '0;
    end else begin
        if (dmem_req) begin
            if (dmem_req_valid) begin
                $display("%x %x %x %x", dmem_addr, mbus.addr, mbus.rdata, n.pe_inst[0].pe_core.instruction_mem[0]);
                dmem_resp   <= SCR1_MEM_RESP_RDY_OK;
                if (dmem_cmd == SCR1_MEM_CMD_RD) begin
                    //dmem_rdata <= mbus.rdata;
                    /*case (dmem_addr[NPU_ADDR_WIDTH-1:0])
                        NPU_CONTROL      : dmem_rdata    <= `SCR1_DMEM_DWIDTH'(CONS);
                        NPU_FIFO         : begin dmem_rdata    <= `SCR1_DMEM_DWIDTH'(val); val <= val + 1; end
                        default                 : begin end
                    endcase*/
                end /*else if (dmem_cmd == SCR1_MEM_CMD_WR) begin
                    case (dmem_addr[NPU_ADDR_WIDTH-1:0])
                        NPU_FIFO         : val <=  dmem_wdata;
                        default                 : begin end
                    endcase
                end*/
            end else begin
                dmem_resp   <= SCR1_MEM_RESP_RDY_ER;
            end
        end else begin
            dmem_resp   <= SCR1_MEM_RESP_NOTRDY;
            //dmem_rdata  <= '0;
        end
    end
end

endmodule : npu_ahb_converter
