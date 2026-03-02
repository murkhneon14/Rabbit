import { NextResponse } from "next/server";
import Razorpay from "razorpay";
import fs from "fs";
import path from "path";

const razorpay = new Razorpay({
    key_id: process.env.RAZORPAY_KEY_ID || "",
    key_secret: process.env.RAZORPAY_KEY_SECRET || "",
});

const ORDERS_FILE = path.join(process.cwd(), "data", "orders.json");

function ensureDataDir() {
    const dir = path.dirname(ORDERS_FILE);
    if (!fs.existsSync(dir)) {
        fs.mkdirSync(dir, { recursive: true });
    }
    if (!fs.existsSync(ORDERS_FILE)) {
        fs.writeFileSync(ORDERS_FILE, "[]", "utf-8");
    }
}

function readOrders() {
    ensureDataDir();
    const data = fs.readFileSync(ORDERS_FILE, "utf-8");
    return JSON.parse(data);
}

function writeOrders(orders: unknown[]) {
    ensureDataDir();
    fs.writeFileSync(ORDERS_FILE, JSON.stringify(orders, null, 2), "utf-8");
}

export async function POST(request: Request) {
    try {
        const body = await request.json();
        const { amount, customerDetails } = body;

        if (!amount || !customerDetails) {
            return NextResponse.json(
                { error: "Missing required fields" },
                { status: 400 }
            );
        }

        // Validate customer details
        const { name, phone, address } = customerDetails;
        if (!name || !phone || !address?.line1 || !address?.city || !address?.state || !address?.pincode) {
            return NextResponse.json(
                { error: "Incomplete customer details" },
                { status: 400 }
            );
        }

        // Create Razorpay order
        const order = await razorpay.orders.create({
            amount: amount * 100, // Convert to paise
            currency: "INR",
            receipt: `rabbit_${Date.now()}`,
            notes: {
                customer_name: name,
                customer_phone: phone,
                customer_email: customerDetails.email || "",
                shipping_address: `${address.line1}, ${address.line2 || ""}, ${address.city}, ${address.state} - ${address.pincode}`,
            },
        });

        // Save order to local file
        const orders = readOrders();
        orders.push({
            orderId: order.id,
            amount: amount,
            status: "created",
            customerDetails,
            createdAt: new Date().toISOString(),
        });
        writeOrders(orders);

        return NextResponse.json({
            orderId: order.id,
            amount: order.amount,
            currency: order.currency,
        });
    } catch (error: unknown) {
        console.error("Error creating order:", error);
        const message =
            error instanceof Error ? error.message : "Failed to create order";
        return NextResponse.json({ error: message }, { status: 500 });
    }
}
