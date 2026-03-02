import { NextResponse } from "next/server";
import crypto from "crypto";
import fs from "fs";
import path from "path";

const ORDERS_FILE = path.join(process.cwd(), "data", "orders.json");

function readOrders() {
    if (!fs.existsSync(ORDERS_FILE)) return [];
    const data = fs.readFileSync(ORDERS_FILE, "utf-8");
    return JSON.parse(data);
}

function writeOrders(orders: unknown[]) {
    fs.writeFileSync(ORDERS_FILE, JSON.stringify(orders, null, 2), "utf-8");
}

export async function POST(request: Request) {
    try {
        const body = await request.json();
        const { razorpay_order_id, razorpay_payment_id, razorpay_signature } = body;

        if (!razorpay_order_id || !razorpay_payment_id || !razorpay_signature) {
            return NextResponse.json(
                { error: "Missing payment details", verified: false },
                { status: 400 }
            );
        }

        // Verify signature
        const keySecret = process.env.RAZORPAY_KEY_SECRET || "";
        const generatedSignature = crypto
            .createHmac("sha256", keySecret)
            .update(`${razorpay_order_id}|${razorpay_payment_id}`)
            .digest("hex");

        const isValid = generatedSignature === razorpay_signature;

        if (isValid) {
            // Update order status in local file
            const orders = readOrders();
            interface Order {
                orderId: string;
                status: string;
                paymentId?: string;
                paidAt?: string;
                [key: string]: unknown;
            }
            const orderIndex = orders.findIndex(
                (o: Order) => o.orderId === razorpay_order_id
            );
            if (orderIndex !== -1) {
                orders[orderIndex].status = "paid";
                orders[orderIndex].paymentId = razorpay_payment_id;
                orders[orderIndex].paidAt = new Date().toISOString();
                writeOrders(orders);
            }

            return NextResponse.json({
                verified: true,
                message: "Payment verified successfully",
            });
        } else {
            return NextResponse.json(
                {
                    verified: false,
                    error: "Payment signature verification failed",
                },
                { status: 400 }
            );
        }
    } catch (error: unknown) {
        console.error("Error verifying payment:", error);
        const message =
            error instanceof Error ? error.message : "Verification failed";
        return NextResponse.json(
            { error: message, verified: false },
            { status: 500 }
        );
    }
}
