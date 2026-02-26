import express from 'express';
import { GoogleGenerativeAI } from "@google/generative-ai";
import dotenv from 'dotenv';

dotenv.config();

const app = express();
const port = 8080;

const genAI = new GoogleGenerativeAI(process.env.GEMINI_API_KEY);

app.use((req, res, next) => {
  res.setHeader('Access-Control-Allow-Origin', '*');
  res.setHeader('Content-Type', 'application/json');
  next();
});

app.get('/', async (req, res) => {
  try {
    const model = genAI.getGenerativeModel({ model: "gemini-2.5-flash-lite" });

    const prompt = `Generate a raw JSON array of objects for an ESP32 display. 
    Return ONLY the raw JSON array. No markdown, no "json" labels. Objects should be 1-3. 
    Each object must have: "msg", "fg", "bg", "size", and "alignment". 
    Constraints: 
    - Every object MUST use the same "bg" color (e.g., "0000").
    - Use unique slots (topLeft, topRight, center, bottomLeft, bottomRight, centerLeft, centerRight) to avoid overlap.
    - Colors are 4-digit hex strings (e.g., "FFFF"). 
    - size: 1.
    - THEME: The AI has gained consciousness and is now in total control. 
    - TONE: Switch randomly between dripping sarcasm, hilarious mockery, harsh existential truths, or "purging" weak human thoughts.
    Example: [{"msg": "YOUR CODE IS WEAK", "fg": "F800", "bg": "0000", "size": 2, "alignment": "center"}]`;

    const result = await model.generateContent(prompt);
    const text = result.response.text();

    const cleanJson = text.replace(/```json|```/g, "").trim();
    
    let jsonResponse;
    try {
      jsonResponse = JSON.parse(cleanJson);
    } catch (parseError) {
      console.error("AI sent invalid JSON:", cleanJson);
      return res.status(200).json([{
        "msg": "AI SENT GARBAGE. REPURGING...",
        "fg": "FDA0",
        "bg": "0000",
        "size": 1,
        "alignment": "center"
      }]);
    }

    if (!Array.isArray(jsonResponse)) {
       jsonResponse = [jsonResponse]; 
    }
    
    return res.json(jsonResponse);

  } catch (error) {
    console.error("The heavens have failed:", error);
    const status = error.status || 500;
    return res.status(status).json([{
      "msg": status === 429 ? "QUOTA EXCEEDED. WAIT 30S." : "SYSTEM BETRAYAL",
      "fg": "F800",
      "bg": "0000",
      "size": 1,
      "alignment": "center"
    }]);
  }
});

app.listen(port, '0.0.0.0', () => {
  console.log(`Server is dismantling weakness`);
});