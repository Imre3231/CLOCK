`timescale 1ns/1ps
`default_nettype none

// ============================================================================
// w7_rx -- the PIC's time packets (clock_link.c), 17 bytes:
//   A5 5A C3 3C, flags, hour, minute, second, day, month, year, weekday,
//   lead, mdays, pdays, seq, check   (bytes 4..16 sum to 0 mod 256)
// flags: bit 0 RUN, 1 WIDE (16:9), 2 H12, 3 MONDAY.
// The sync restarts a packet at any point; a packet with a bad sum or a field
// out of range is dropped.
// ============================================================================
module w7_rx (
    input  wire       clk,
    input  wire       rst,
    input  wire       bv,                      // b holds a byte
    input  wire [7:0] b,
    output reg        pkt_v = 1'b0,            // pulse: the fields below are a new packet
    output reg  [3:0] flags = 4'd0,
    output reg  [4:0] hour = 5'd0,
    output reg  [5:0] minute = 6'd0,
    output reg  [5:0] second = 6'd0,
    output reg  [4:0] day = 5'd0,
    output reg  [3:0] month = 4'd0,
    output reg  [6:0] year = 7'd0,
    output reg  [2:0] weekday = 3'd0,
    output reg  [2:0] lead = 3'd0,
    output reg  [4:0] mdays = 5'd0,
    output reg  [4:0] pdays = 5'd0
);

reg  [23:0] sy = 24'd0;                        // the last three bytes
reg  [95:0] f = 96'd0;                         // flags .. seq, flags highest
reg  [3:0]  n = 4'd15;                         // bytes after the sync; 15: hunting
reg  [7:0]  sum = 8'd0;

// fields of a complete packet (f holds bytes 4..15, b is the check byte)
wire [7:0]  p_fl = f[95:88], p_h = f[87:80], p_mi = f[79:72], p_s = f[71:64], p_d = f[63:56];
wire [7:0]  p_mo = f[55:48], p_y = f[47:40], p_wd = f[39:32], p_ld = f[31:24], p_md = f[23:16], p_pd = f[15:8];
wire        ok = (sum + b == 8'd0) && (p_h < 8'd24) && (p_mi < 8'd60) && (p_s < 8'd60) &&
                 (p_d != 8'd0) && (p_d <= p_md) && (p_mo != 8'd0) && (p_mo < 8'd13) && (p_y < 8'd100) &&
                 (p_wd < 8'd7) && (p_ld < 8'd8) && (p_md >= 8'd28) && (p_md < 8'd32) &&
                 (p_pd >= 8'd28) && (p_pd < 8'd32);

always @(posedge clk) begin
    pkt_v <= 1'b0;
    if (rst) begin
        n <= 4'd15; sy <= 24'd0;
    end else if (bv) begin
        sy <= {sy[15:0], b};
        if ({sy, b} == 32'hA55AC33C) begin     // sync: a packet starts
            n <= 4'd0; sum <= 8'd0;
        end else if (n != 4'd15) begin
            if (n == 4'd12) begin              // the check byte
                n <= 4'd15;
                if (ok) begin
                    pkt_v <= 1'b1;
                    flags <= p_fl[3:0]; hour <= p_h[4:0]; minute <= p_mi[5:0]; second <= p_s[5:0];
                    day <= p_d[4:0]; month <= p_mo[3:0]; year <= p_y[6:0]; weekday <= p_wd[2:0];
                    lead <= p_ld[2:0]; mdays <= p_md[4:0]; pdays <= p_pd[4:0];
                end
            end else begin
                f <= {f[87:0], b}; sum <= sum + b; n <= n + 1'b1;
            end
        end
    end
end

endmodule

`default_nettype wire
